#include "java/lang/Math.h"
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/Calligraphic3DBuffer.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Intersection.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Volume.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/render/ClipSpaceLineProjector.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"
#include "vsdk/toolkit/render/hiddenLine/_AppelRenderGeneration.h"
#include "java/lang/String.h"
#include "java/lang/System.h"
#include <pthread.h>

int HiddenLineRenderer::debugEdgeIndex = -1;

namespace {

/// `edgeIndex` of the free lines, which are not edges of any solid
const int FREE_LINE_EDGE_INDEX = -2;

void debugSplit(_AppelEdgeOutput* output, int debugEdge, int edgeIndex,
                const java::String& message)
{
    if ( edgeIndex == debugEdge ) {
        java::String line = java::String("[AppelSplit e") +
            java::String::valueOf(edgeIndex) + "] " + message;
        if ( output != 0 && output->debugMessages != 0 ) {
            output->debugMessages->add(line);
        }
        else {
            java::System::out.println(line.c_str());
        }
    }
}

/**
Owners of the visibility-query caches of the solids
(`PolyhedralBoundedSolid::beginVisibilityQueries`), which belong to the
solids: a rendering that clears them (`endVisibilityQueries`) must not do it
while another one is still querying the same solid. Each rendering takes all
its solids before beginning their caches and gives them back after ending
them; one that needs a solid taken by another rendering waits for it.
*/
class _AppelQueryCacheOwners {
private:
    class Entry {
    public:
        const PolyhedralBoundedSolid* solid;
        const void* owner;

        Entry() : solid(0), owner(0) {}
        Entry(const PolyhedralBoundedSolid* solid, const void* owner)
            : solid(solid), owner(owner) {}
    };

    static pthread_mutex_t mutex;
    static pthread_cond_t released;
    static java::ArrayList<Entry>* entries;

    static long int find(const PolyhedralBoundedSolid* solid)
    {
        for ( long int i = 0; entries != 0 && i < entries->size(); i++ ) {
            if ( entries->get(i).solid == solid ) {
                return i;
            }
        }
        return -1;
    }

    static bool isAnyTaken(
        const java::ArrayList<PolyhedralBoundedSolid*>& solids,
        const void* owner)
    {
        for ( long int i = 0; i < solids.size(); i++ ) {
            long int index = find(solids.get(i));
            if ( index >= 0 && entries->get(index).owner != owner ) {
                return true;
            }
        }
        return false;
    }

public:
    static void acquire(const java::ArrayList<PolyhedralBoundedSolid*>& solids,
                        const void* owner)
    {
        pthread_mutex_lock(&mutex);
        if ( entries == 0 ) {
            entries = new java::ArrayList<Entry>();
        }
        while ( isAnyTaken(solids, owner) ) {
            pthread_cond_wait(&released, &mutex);
        }
        for ( long int i = 0; i < solids.size(); i++ ) {
            if ( find(solids.get(i)) < 0 ) {
                entries->add(Entry(solids.get(i), owner));
            }
        }
        pthread_mutex_unlock(&mutex);
    }

    static void release(const java::ArrayList<PolyhedralBoundedSolid*>& solids,
                        const void* owner)
    {
        pthread_mutex_lock(&mutex);
        for ( long int i = 0; i < solids.size(); i++ ) {
            long int index = find(solids.get(i));
            if ( index >= 0 && entries->get(index).owner == owner ) {
                entries->remove(index);
            }
        }
        pthread_cond_broadcast(&released);
        pthread_mutex_unlock(&mutex);
    }

    static bool isTaken(const PolyhedralBoundedSolid* solid)
    {
        pthread_mutex_lock(&mutex);
        bool taken = find(solid) >= 0;
        pthread_mutex_unlock(&mutex);
        return taken;
    }
};

pthread_mutex_t _AppelQueryCacheOwners::mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t _AppelQueryCacheOwners::released = PTHREAD_COND_INITIALIZER;
java::ArrayList<_AppelQueryCacheOwners::Entry>* _AppelQueryCacheOwners::entries = 0;

/**
Ends the visibility queries of a rendering when it goes out of scope, also
when its processing throws.
*/
class _AppelVisibilityQueryScope {
private:
    java::ArrayList<PolyhedralBoundedSolid*>& querySolids;
    const void* owner;

    _AppelVisibilityQueryScope(const _AppelVisibilityQueryScope& other);
    _AppelVisibilityQueryScope& operator=(const _AppelVisibilityQueryScope& other);

public:
    _AppelVisibilityQueryScope(java::ArrayList<PolyhedralBoundedSolid*>& querySolids,
                               const void* owner)
        : querySolids(querySolids), owner(owner)
    {
    }

    ~_AppelVisibilityQueryScope()
    {
        HiddenLineRenderer::endVisibilityQueries(querySolids, owner);
    }
};

java::String format5(double value)
{
    return java::String::format("%.5f", value);
}

class AppelEdgeSegment {
public:
    double lineParameter;
    int deltaQI;

    AppelEdgeSegment() : lineParameter(0.0), deltaQI(0) {}

    bool samePosition(const AppelEdgeSegment& other) const
    {
        return std::abs(lineParameter - other.lineParameter) <= VSDK::EPSILON;
    }
};

/**
Projects a segment to the normalized device coordinates of the camera and
adds the part of it inside the view volume to a line set.
*/
void addProjectedLine(
    Calligraphic2DBuffer* lineSet,
    const Vector3Dd& point0,
    const Vector3Dd& point1,
    const ClipSpaceLineProjector* projector)
{
    if (lineSet == 0 || projector == 0) {
        return;
    }
    projector->addSegment(lineSet, point0, point1);
}

Vector3Dd transformToWorld(SimpleBody* body, const Vector3Dd& localPoint)
{
    if (body == 0) {
        return localPoint;
    }
    return body->getTransformationMatrix().multiply(localPoint);
}

Vector3Dd transformToLocal(SimpleBody* body, const Vector3Dd& worldPoint)
{
    if (body == 0) {
        return worldPoint;
    }
    if (!body->supportsDecomposedPlacement()) {
        // An affine placement with a shear: it has no rotation nor scale
        Matrix4x4d forward;
        Matrix4x4d inverse;
        body->queryAffinePlacement(forward, inverse);
        return inverse.multiply(worldPoint);
    }

    Vector3Dd translatedPoint = worldPoint.subtract(body->getPosition());
    Vector3Dd rotatedPoint = body->getRotationInverse().multiply(translatedPoint);
    Vector3Dd scale = body->getScale();

    double x = std::abs(scale.x()) > VSDK::EPSILON ? rotatedPoint.x() / scale.x() : 0.0;
    double y = std::abs(scale.y()) > VSDK::EPSILON ? rotatedPoint.y() / scale.y() : 0.0;
    double z = std::abs(scale.z()) > VSDK::EPSILON ? rotatedPoint.z() / scale.z() : 0.0;
    return Vector3Dd(x, y, z);
}

InfinitePlane* getWorldContainingPlane(
    _PolyhedralBoundedSolidFace* face,
    SimpleBody* body)
{
    if (face == 0) {
        return 0;
    }

    InfinitePlane* localPlane = face->getContainingPlane();
    if (localPlane == 0) {
        return 0;
    }

    Vector3Dd pointOnFace;
    bool foundPoint = false;
    for (long int i = 0; i < face->boundariesList.size() && !foundPoint; ++i) {
        _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(i);
        _PolyhedralBoundedSolidHalfEdge* he =
            loop != 0 ? loop->boundaryStartHalfEdge : 0;
        if (he != 0 && he->startingVertex != 0) {
            pointOnFace = he->startingVertex->position;
            foundPoint = true;
        }
    }

    if (!foundPoint) {
        delete localPlane;
        return 0;
    }

    Vector3Dd worldPoint = transformToWorld(body, pointOnFace);
    Vector3Dd localNormal = localPlane->getNormal();
    delete localPlane;

    Vector3Dd worldNormal = body == 0 ?
        localNormal : body->transformNormalToWorld(localNormal);

    if (worldNormal.length() <= VSDK::EPSILON) {
        return 0;
    }

    return new InfinitePlane(worldNormal.normalized(), worldPoint);
}

int isFaceVisibleFromCameraTransformed(
    _PolyhedralBoundedSolidFace* face,
    SimpleBody* body,
    const Camera* camera)
{
    if (face == 0 || camera == 0) {
        return 0;
    }

    Vector3Dd iv(1, 0, 0);
    Vector3Dd viewingVector = camera->getRotation().multiply(iv);
    InfinitePlane* plane = getWorldContainingPlane(face, body);
    if (plane == 0) {
        return 0;
    }
    Vector3Dd n = plane->getNormal().normalized();
    delete plane;

    if (camera->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL) {
        viewingVector = viewingVector.normalized();
        double dot = n.dotProduct(viewingVector);
        if (dot > VSDK::EPSILON) {
            return -1;
        }
        else if (dot < -VSDK::EPSILON) {
            return 1;
        }
        return 0;
    }

    Vector3Dd cameraPosition = camera->getPosition();
    for (long int i = 0; i < face->boundariesList.size(); ++i) {
        _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(i);
        if (loop == 0 || loop->boundaryStartHalfEdge == 0) {
            continue;
        }
        _PolyhedralBoundedSolidHalfEdge* he = loop->boundaryStartHalfEdge;
        _PolyhedralBoundedSolidHalfEdge* heStart = he;
        do {
            he = he->next();
            if (he == 0 || he->startingVertex == 0) {
                break;
            }
            Vector3Dd p = transformToWorld(body, he->startingVertex->position);
            Vector3Dd t = p.subtract(cameraPosition).multiply(-1).normalized();
            if (t.dotProduct(n) > 0.0) {
                return 1;
            }
        } while (he != heStart);
    }
    return -1;
}

void buildCache(
    java::ArrayList<HiddenLineQuerySolid>& solids,
    SimpleBody* body,
    PolyhedralBoundedSolid* solid,
    java::ArrayList<_AppelEdgeCache*>& cache,
    java::ArrayList<_AppelEdgeCache*>& contourCache,
    const Camera* camera,
    bool ownsSolid)
{
    if (body == 0 || solid == 0) {
        return;
    }

    HiddenLineQuerySolid querySolid;
    querySolid.body = body;
    querySolid.solid = solid;
    querySolid.ownsSolid = ownsSolid;
    solids.add(querySolid);

    Vector3Dd prevEnd;
    bool hasPrevEnd = false;
    CircularArrayList<_PolyhedralBoundedSolidEdge*>& edges = solid->getEdgesList();

    for (long int i = 0; i < edges.size(); ++i) {
        _PolyhedralBoundedSolidEdge* edge = edges.get(i);
        if (edge == 0 || edge->leftHalf == 0 || edge->rightHalf == 0 ||
            edge->leftHalf->startingVertex == 0 ||
            edge->rightHalf->startingVertex == 0) {
            continue;
        }

        _PolyhedralBoundedSolidFace* face1 = edge->leftHalf->parentLoop != 0 ?
            edge->leftHalf->parentLoop->parentFace : 0;
        _PolyhedralBoundedSolidFace* face2 = edge->rightHalf->parentLoop != 0 ?
            edge->rightHalf->parentLoop->parentFace : 0;
        if (face1 == 0 || face2 == 0) {
            continue;
        }

        Vector3Dd startPosition =
            transformToWorld(body, edge->leftHalf->startingVertex->position);
        Vector3Dd endPosition =
            transformToWorld(body, edge->rightHalf->startingVertex->position);
        bool f1 = isFaceVisibleFromCameraTransformed(face1, body, camera) >= 0;
        bool f2 = isFaceVisibleFromCameraTransformed(face2, body, camera) >= 0;

        // On the heap, as the references of the Java version: contourCache
        // keeps pointers to them while cache grows.
        cache.add(new _AppelEdgeCache());
        _AppelEdgeCache& materialLine = *cache.get(cache.size() - 1);
        materialLine.setStart(startPosition);
        materialLine.setEnd(endPosition);
        materialLine.direction = endPosition.subtract(startPosition);
        materialLine.ownerBody = body;
        materialLine.ownerSolid = solid;
        materialLine.leftFace = face1;
        materialLine.rightFace = face2;
        materialLine.edgeIndex = static_cast<int>(i);
        materialLine.ordinal = static_cast<int>(cache.size() - 1);
        materialLine.onSequence = hasPrevEnd &&
            prevEnd.subtract(startPosition).length() < VSDK::EPSILON;

        if (!f1 && !f2) {
            materialLine.edgeType = _AppelEdgeCache::HIDDEN_LINE;
        }
        else if ((f1 && !f2) || (!f1 && f2)) {
            materialLine.edgeType = _AppelEdgeCache::CONTOUR_LINE;
            materialLine.visibleEdgeForContourLine = f1 ? face1 : face2;
            materialLine.visibleEdgeBody = body;
            contourCache.add(&materialLine);
        }
        else {
            materialLine.edgeType = _AppelEdgeCache::VISIBLE_LINE;
        }

        prevEnd = Vector3Dd::copyOf(endPosition);
        hasPrevEnd = true;
    }
}

int computeMidpointQuantitativeInvisibility(
    java::ArrayList<HiddenLineQuerySolid>& solids,
    const Camera* camera,
    const Vector3Dd& midpoint)
{
    int qi = 0;
    for (long int i = 0; i < solids.size(); ++i) {
        // As Java, through the body: its own world to object transform
        // (and the quantitative invisibility of its own geometry)
        SimpleBody* body = solids.get(i).body;
        if (body == 0) {
            continue;
        }
        qi += body->computeQuantitativeInvisibility(
            camera->getPosition(), midpoint);
    }
    return qi;
}

bool isUnitInterval(double t)
{
    return t >= VSDK::EPSILON && t <= 1.0 - VSDK::EPSILON;
}

HiddenLineRenderer::AppelEdgeDump* createEdgeDump(const _AppelEdgeCache& edge)
{
    HiddenLineRenderer::AppelEdgeDump* dump =
        new HiddenLineRenderer::AppelEdgeDump();
    dump->edgeIndex = edge.edgeIndex;
    dump->edgeType = edge.edgeType;
    dump->edgeTypeName = HiddenLineRenderer::edgeTypeName(edge.edgeType);
    dump->face1Id = edge.leftFace != 0 ? edge.leftFace->id : -1;
    dump->face2Id = edge.rightFace != 0 ? edge.rightFace->id : -1;
    dump->start = Vector3Dd(edge.start);
    dump->end = Vector3Dd(edge.end);
    return dump;
}

/**
Adds to `segments` the line parameters where an edge (or a free line) is
crossed in the image by a contour line: the piercing points of the
sweeping planes "SP2" of the contours (from the eye along each contour
line, figure [APPE1967].5) with the edge, for the contours that pierce
the sweeping plane "SP1" of the edge (the triangle `sp1a`, `sp1b`,
`sp1c`). The quantitative invisibility of a line of a solid can only
change at those points.
*/
void addContourCrossings(
    _AppelEdgeCache& inEdge,
    const Vector3Dd& sp1a,
    const Vector3Dd& sp1b,
    const Vector3Dd& sp1c,
    const Camera* inCamera,
    java::ArrayList<_AppelEdgeCache*>& contourCache,
    java::ArrayList<AppelEdgeSegment>& segments,
    int debugEdge,
    _AppelEdgeOutput* output)
{
    Vector3Dd sp2c = inCamera->getPosition();

    for (long int i = 0; i < contourCache.size(); ++i) {
        _AppelEdgeCache* cl = contourCache.get(i);
        if (cl == 0 || cl == &inEdge) {
            continue;
        }

        // As Java, `withDirection` keeps the contour direction unnormalized
        // (the constructors normalize it), so `t0` is the contour length
        // The contour is extended by a tolerance at both ends: a contour
        // that crosses the edge in the image at one of its vertices (where
        // it meets the next contour) must still split the edge, and neither
        // of the two contours would if they were shortened. A split at an end
        // of the edge, as from a contour that shares a vertex with it, is
        // dropped by isUnitInterval.
        Ray ray = Ray()
            .withOrigin(cl->start.subtract(cl->direction.multiply(3 * VSDK::EPSILON)))
            .withDirection(cl->direction);
        double t0 = ray.getDirection().length() + 6 * VSDK::EPSILON;
        ray = ray.withDirection(ray.getDirection().normalized());
        Intersection* hit = Triangle::doIntersectionWithTriangle(
            ray, sp1a, sp1b, sp1c);
        if (inEdge.edgeIndex == debugEdge && hit != 0) {
            debugSplit(output, debugEdge, inEdge.edgeIndex,
                java::String("contour cl.edgeIndex=") +
                java::String::valueOf(cl->edgeIndex) + " sweepHit t=" +
                format5(hit->t) + " t0=" + format5(t0) + " accepted=" +
                (hit->t < t0 ? "true" : "false"));
        }
        if (hit != 0 && hit->t < t0) {
            InfinitePlane plane(cl->start, cl->end, sp2c);
            Ray edgeRay(inEdge.start, inEdge.direction.normalized());
            Ray* planeHit = plane.doIntersectionFirstHit(edgeRay);
            if (planeHit == 0) {
                debugSplit(output, debugEdge, inEdge.edgeIndex,
                    java::String("  cl=") +
                    java::String::valueOf(cl->edgeIndex) +
                    " DISCARDED: edge/SP2 plane intersection null");
            }
            else {
                AppelEdgeSegment segment;
                segment.lineParameter = planeHit->getT() / inEdge.direction.length();
                if (!isUnitInterval(segment.lineParameter)) {
                    debugSplit(output, debugEdge, inEdge.edgeIndex,
                        java::String("  cl=") +
                        java::String::valueOf(cl->edgeIndex) +
                        " DISCARDED: split t=" + format5(segment.lineParameter) +
                        " outside unit interval");
                }
                else {
                    debugSplit(output, debugEdge, inEdge.edgeIndex,
                        java::String("  cl=") +
                        java::String::valueOf(cl->edgeIndex) +
                        " ADDED split t=" + format5(segment.lineParameter));
                    segments.add(segment);
                }
                delete planeHit;
            }
        }
        delete hit;
    }
}

/**
Sorts the breaking points of a line by their line parameter.
*/
void sortAndMergeSegments(java::ArrayList<AppelEdgeSegment>& segments)
{
    segments.sort([](const AppelEdgeSegment& a, const AppelEdgeSegment& b) {
            if (a.lineParameter < b.lineParameter - VSDK::EPSILON) return true;
            if (a.lineParameter > b.lineParameter + VSDK::EPSILON) return false;
            return false;
        });

    for (size_t i = 0; i + 1 < static_cast<size_t>(segments.size()); ) {
        if (segments.get(i).samePosition(segments.get(i + 1))) {
            segments.get(i + 1).deltaQI += segments.get(i).deltaQI;
            segments.remove(static_cast<long>(i));
        }
        else {
            ++i;
        }
    }
}

bool segmentOverlapsMinMax(const Vector3Dd& a, const Vector3Dd& b,
                           const double* minmax)
{
    double tolerance = 10*VSDK::EPSILON;

    if ( minmax == 0 ) {
        return true;
    }
    return java::Math::max(a.x(), b.x()) >= minmax[0] - tolerance &&
           java::Math::min(a.x(), b.x()) <= minmax[3] + tolerance &&
           java::Math::max(a.y(), b.y()) >= minmax[1] - tolerance &&
           java::Math::min(a.y(), b.y()) <= minmax[4] + tolerance &&
           java::Math::max(a.z(), b.z()) >= minmax[2] - tolerance &&
           java::Math::min(a.z(), b.z()) <= minmax[5] + tolerance;
}

/**
Adds to `segments` the line parameters where a free line pierces the
boundary of a solid: unlike the edges of the solids, which never cross
other faces (see `buildCache`), a free line can pass through a solid (i.e.
a reference grid through the solids standing on it), and its quantitative
invisibility also changes there, where its visible part enters into the
solid.
The test is made in the coordinates of each solid, where the line
parameter is the same (it is preserved by affine transformations): the
crossing with the containing plane of each face is a piercing point if it
lies on the boundary of the solid.
(C++ port: the boundary representation of each solid is the one kept with
its body in `solids`.)
*/
void addSolidPiercings(
    java::ArrayList<HiddenLineQuerySolid>& solids,
    _AppelEdgeCache& inLine,
    java::ArrayList<AppelEdgeSegment>& segments)
{
    long int i;
    int j;

    for ( i = 0; i < solids.size(); i++ ) {
        SimpleBody* body = solids.get(i).body;
        PolyhedralBoundedSolid* brep = solids.get(i).solid;
        Vector3Dd a = transformToLocal(body, inLine.start);
        Vector3Dd b = transformToLocal(body, inLine.end);

        double* minmax = brep->getMinMax();
        bool overlaps = segmentOverlapsMinMax(a, b, minmax);
        delete[] minmax;
        if ( !overlaps ) {
            continue;
        }
        for ( j = 0; j < brep->getPolygonsList().size(); j++ ) {
            InfinitePlane* plane =
                brep->getPolygonsList().get(j)->getContainingPlane();
            if ( plane == 0 ) {
                continue;
            }
            double da = plane->pointDistance(a);
            double db = plane->pointDistance(b);
            delete plane;
            if ( da * db >= 0.0 ) {
                // Both ends at the same side, or one of them on the plane
                // (then it is a breaking point of the line already)
                continue;
            }
            double t = da / (da - db);
            if ( !isUnitInterval(t) ) {
                continue;
            }
            Vector3Dd p = a.add(b.subtract(a).multiply(t));
            if ( brep->doContainmentTest(p, 10*VSDK::EPSILON) != Geometry::LIMIT ) {
                continue;
            }
            AppelEdgeSegment segment;
            segment.lineParameter = t;
            segments.add(segment);
        }
    }
}

/**
Draws a free line: a line that is not an edge of any of the solids (i.e.
a curve or a reference grid), so it is hidden by the solids but does not
hide anything, nor is a contour. As the lines of the solids, it is broken
where its quantitative invisibility can change (where contour lines cross
it in the image, and where it pierces a solid), and each sub-segment is
classified by the quantitative invisibility of its midpoint.
*/
void processFreeLineToBeDrawn(
    java::ArrayList<HiddenLineQuerySolid>& solids,
    _AppelEdgeCache& inLine,
    const Camera* inCamera,
    const ClipSpaceLineProjector* projector,
    Calligraphic2DBuffer* outVisibleLineSet,
    Calligraphic2DBuffer* outHiddenLineSet,
    java::ArrayList<_AppelEdgeCache*>& contourCache,
    int debugEdge)
{
    if ( inLine.direction.length() < VSDK::EPSILON ) {
        return;
    }

    java::ArrayList<AppelEdgeSegment> segments;
    segments.add(AppelEdgeSegment());
    addContourCrossings(inLine, inLine.start, inLine.end,
        inCamera->getPosition(), inCamera, contourCache, segments,
        debugEdge, 0);
    addSolidPiercings(solids, inLine, segments);
    AppelEdgeSegment endSegment;
    endSegment.lineParameter = 1.0;
    segments.add(endSegment);
    sortAndMergeSegments(segments);

    for (long int i = 0; i + 1 < segments.size(); ++i) {
        double val1 = segments.get(i).lineParameter;
        double val2 = segments.get(i + 1).lineParameter;
        Vector3Dd pos1 = inLine.start.add(inLine.direction.multiply(val1));
        Vector3Dd pos2 = inLine.start.add(inLine.direction.multiply(val2));
        Vector3Dd posx = inLine.start.add(
            inLine.direction.multiply((val1 + val2) / 2));

        if ( computeMidpointQuantitativeInvisibility(solids, inCamera,
                 posx) == 0 ) {
            addProjectedLine(outVisibleLineSet, pos1, pos2, projector);
        }
        else {
            addProjectedLine(outHiddenLineSet, pos1, pos2, projector);
        }
    }
}

void processLineToBeDrawn(
    java::ArrayList<HiddenLineQuerySolid>& solids,
    _AppelEdgeCache& inEdge,
    const Camera* inCamera,
    const ClipSpaceLineProjector* projector,
    Calligraphic2DBuffer* outVisibleContourLineSet,
    Calligraphic2DBuffer* outVisibleNonContourLineSet,
    Calligraphic2DBuffer* outHiddenLineSet,
    java::ArrayList<_AppelEdgeCache*>& contourCache,
    HiddenLineRenderer::AppelEdgeDump* edgeDump,
    int debugEdge,
    _AppelEdgeOutput* output)
{
    //- 1. Compute the sweep plane triangle ---------------------------
    // Defines plane "SP1" on figure [APPE1967].5.
    Vector3Dd sp1a = inEdge.start;
    Vector3Dd sp1b = inEdge.end;
    Vector3Dd sp1c = inCamera->getPosition();

    //- 2. Break current edge into segments ---------------------------
    java::ArrayList<AppelEdgeSegment> segments;
    segments.add(AppelEdgeSegment());
    addContourCrossings(inEdge, sp1a, sp1b, sp1c, inCamera, contourCache,
        segments, debugEdge, output);
    AppelEdgeSegment endSegment;
    endSegment.lineParameter = 1.0;
    segments.add(endSegment);

    //- 3. Sort segment set -------------------------------------------
    sortAndMergeSegments(segments);

    for (size_t i = 0; i + 1 < static_cast<size_t>(segments.size()); ++i) {
        double t1 = segments.get(i).lineParameter;
        double t2 = segments.get(i + 1).lineParameter;
        Vector3Dd pos1 = inEdge.start.add(inEdge.direction.multiply(t1));
        Vector3Dd pos2 = inEdge.start.add(inEdge.direction.multiply(t2));
        Vector3Dd midpoint = inEdge.start.add(
            inEdge.direction.multiply((t1 + t2) * 0.5));

        int midpointQi =
            computeMidpointQuantitativeInvisibility(solids, inCamera, midpoint);

        if (midpointQi == 0) {
            if (inEdge.edgeType == _AppelEdgeCache::CONTOUR_LINE) {
                addProjectedLine(outVisibleContourLineSet, pos1, pos2, projector);
            }
            else {
                addProjectedLine(outVisibleNonContourLineSet, pos1, pos2, projector);
            }
        }
        else {
            addProjectedLine(outHiddenLineSet, pos1, pos2, projector);
        }

        if (edgeDump != 0) {
            HiddenLineRenderer::AppelSegmentDump segmentDump;
            segmentDump.tStart = t1;
            segmentDump.tEnd = t2;
            segmentDump.start = Vector3Dd(pos1);
            segmentDump.end = Vector3Dd(pos2);
            segmentDump.midpoint = Vector3Dd(midpoint);
            segmentDump.midpointQuantitativeInvisibility = midpointQi;
            segmentDump.classification = midpointQi == 0 ? "visible" : "hidden";
            edgeDump->segments.add(segmentDump);
        }
    }
}

} // namespace

int HiddenLineRenderer::isFaceVisibleFromCamera(
    _PolyhedralBoundedSolidFace* face,
    const Camera* camera)
{
    if (face == 0 || camera == 0) {
        return 0;
    }

    Vector3Dd iv(1, 0, 0);
    Vector3Dd viewingVector = camera->getRotation().multiply(iv);
    InfinitePlane* plane = face->getContainingPlane();
    if (plane == 0) {
        return 0;
    }
    Vector3Dd n = plane->getNormal().normalized();
    delete plane;

    if (camera->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL) {
        viewingVector = viewingVector.normalized();
        double dot = n.dotProduct(viewingVector);
        if (dot > VSDK::EPSILON) {
            return -1;
        }
        else if (dot < -VSDK::EPSILON) {
            return 1;
        }
        return 0;
    }

    Vector3Dd cameraPosition = camera->getPosition();
    for (long int i = 0; i < face->boundariesList.size(); ++i) {
        _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(i);
        if (loop == 0 || loop->boundaryStartHalfEdge == 0) {
            continue;
        }
        _PolyhedralBoundedSolidHalfEdge* he = loop->boundaryStartHalfEdge;
        _PolyhedralBoundedSolidHalfEdge* heStart = he;
        do {
            he = he->next();
            if (he == 0 || he->startingVertex == 0) {
                break;
            }
            Vector3Dd p = he->startingVertex->position;
            Vector3Dd t = p.subtract(cameraPosition).multiply(-1).normalized();
            if (t.dotProduct(n) > 0.0) {
                return 1;
            }
        } while (he != heStart);
    }
    return -1;
}

java::String HiddenLineRenderer::edgeTypeName(int edgeType)
{
    switch ( edgeType ) {
      case _AppelEdgeCache::HIDDEN_LINE: return "hidden";
      case _AppelEdgeCache::CONTOUR_LINE: return "contour";
      case _AppelEdgeCache::VISIBLE_LINE: return "visible";
      default: return "unknown";
    }
}

/**
Given a viewing camera and a set of bodies, this method generates three
sets of lines for visible/hidden line rendering, as described in
paper [APPE1967] and section [FOLE1992].15.3.2. The resulting line sets
are projected to 2D calligraphic buffers and separated into visible
contour, visible non-contour and hidden segments.
*/
void HiddenLineRenderer::executeAppelAlgorithm(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCamera,
    Calligraphic2DBuffer* outVisibleContourLineSet,
    Calligraphic2DBuffer* outVisibleNonContourLineSet,
    Calligraphic2DBuffer* outHiddenLineSet)
{
    // Rendering path: do not collect the per-edge diagnostic dump
    AppelAlgorithmDump unusedDump;
    runAppelAlgorithm(inSimpleBodyArray, inCamera, outVisibleContourLineSet,
        outVisibleNonContourLineSet, outHiddenLineSet, false, unusedDump,
        0, 0, 0);
}

/**
As `executeAppelAlgorithm`, also presenting sets of free lines: lines
that are not edges of the solids (i.e. curves, or a reference grid), given
in world coordinates, which are hidden by the solids but do not hide
anything. The visible and hidden parts of the lines of
`inFreeLineSets[i]` are reported in `outVisibleFreeLineSets[i]` and
`outHiddenFreeLineSets[i]`, so each set can be drawn with its own style.
*/
void HiddenLineRenderer::executeAppelAlgorithm(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCamera,
    Calligraphic2DBuffer* outVisibleContourLineSet,
    Calligraphic2DBuffer* outVisibleNonContourLineSet,
    Calligraphic2DBuffer* outHiddenLineSet,
    const java::ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets)
{
    AppelAlgorithmDump unusedDump;
    runAppelAlgorithm(inSimpleBodyArray, inCamera, outVisibleContourLineSet,
        outVisibleNonContourLineSet, outHiddenLineSet, false, unusedDump,
        &inFreeLineSets, &outVisibleFreeLineSets, &outHiddenFreeLineSets);
}

void HiddenLineRenderer::executeAppelAlgorithmWithDiagnostics(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCamera,
    Calligraphic2DBuffer* outVisibleContourLineSet,
    Calligraphic2DBuffer* outVisibleNonContourLineSet,
    Calligraphic2DBuffer* outHiddenLineSet,
    AppelAlgorithmDump& outDump)
{
    runAppelAlgorithm(inSimpleBodyArray, inCamera, outVisibleContourLineSet,
        outVisibleNonContourLineSet, outHiddenLineSet, true, outDump,
        0, 0, 0);
}

void HiddenLineRenderer::runAppelAlgorithm(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCamera,
    Calligraphic2DBuffer* outVisibleContourLineSet,
    Calligraphic2DBuffer* outVisibleNonContourLineSet,
    Calligraphic2DBuffer* outHiddenLineSet,
    bool collectDiagnostics,
    AppelAlgorithmDump& outDump,
    const java::ArrayList<Calligraphic3DBuffer*>* inFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>* outVisibleFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>* outHiddenFreeLineSets)
{
    if (inCamera == 0 || outVisibleContourLineSet == 0 ||
        outVisibleNonContourLineSet == 0 || outHiddenLineSet == 0) {
        return;
    }

    // Declared before the scope of the queries: its solids are deleted
    // after their queries end
    _AppelRenderGeneration generation;
    prepareGeneration(inSimpleBodyArray, inCamera, collectDiagnostics,
        generation);
    _AppelEdgeOutput output(outVisibleContourLineSet,
        outVisibleNonContourLineSet, outHiddenLineSet);
    output.edgeDumps = collectDiagnostics ? &outDump.edges : 0;

    java::ArrayList<PolyhedralBoundedSolid*> querySolids;
    beginVisibilityQueries(generation, &generation, querySolids);
    _AppelVisibilityQueryScope queries(querySolids, &generation);

    processEdgeRange(generation, 0, static_cast<int>(generation.cache.size()),
        output);
    if ( inFreeLineSets != 0 ) {
        processFreeLineSets(generation, *inFreeLineSets,
            *outVisibleFreeLineSets, *outHiddenFreeLineSets);
    }
}

_AppelRenderGeneration::_AppelRenderGeneration()
    : solids(),
      cache(),
      contourCache(),
      camera(0),
      projector(0),
      collectDiagnostics(false),
      debugEdgeIndex(-1),
      onlyPolyhedralBoundedSolids(true)
{
}

_AppelRenderGeneration::~_AppelRenderGeneration()
{
    for (long int i = 0; i < solids.size(); ++i) {
        if (solids.get(i).ownsSolid) {
            delete solids.get(i).solid;
            solids.get(i).solid = 0;
        }
    }
    for (long int i = 0; i < cache.size(); ++i) {
        delete cache.get(i);
    }
    delete projector;
}

void HiddenLineRenderer::prepareGeneration(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCamera,
    bool collectDiagnostics,
    _AppelRenderGeneration& outGeneration)
{
    outGeneration.camera = inCamera;
    outGeneration.collectDiagnostics = collectDiagnostics;
    outGeneration.debugEdgeIndex = debugEdgeIndex;
    outGeneration.onlyPolyhedralBoundedSolids = true;

    for (long int i = 0; i < inSimpleBodyArray.size(); ++i) {
        SimpleBody* body = inSimpleBodyArray.get(i);
        if (body == 0 || body->getGeometry() == 0) {
            continue;
        }
        Volume* volume = dynamic_cast<Volume*>(body->getGeometry());
        if (volume == 0) {
            continue;
        }

        PolyhedralBoundedSolid* solid = volume->exportToPolyhedralBoundedSolid();
        if (solid == 0) {
            continue;
        }

        bool ownsSolid = static_cast<Geometry*>(solid) != body->getGeometry();
        if (ownsSolid) {
            outGeneration.onlyPolyhedralBoundedSolids = false;
        }
        buildCache(
            outGeneration.solids,
            body,
            solid,
            outGeneration.cache,
            outGeneration.contourCache,
            inCamera,
            ownsSolid);
    }
    outGeneration.projector = new ClipSpaceLineProjector(inCamera);
}

void HiddenLineRenderer::beginVisibilityQueries(
    _AppelRenderGeneration& generation,
    const void* owner,
    java::ArrayList<PolyhedralBoundedSolid*>& outQuerySolids)
{
    for (long int i = 0; i < generation.solids.size(); ++i) {
        PolyhedralBoundedSolid* solid = generation.solids.get(i).solid;
        bool seen = false;
        for (long int j = 0; j < outQuerySolids.size() && !seen; ++j) {
            seen = outQuerySolids.get(j) == solid;
        }
        if (solid != 0 && !seen) {
            outQuerySolids.add(solid);
        }
    }
    _AppelQueryCacheOwners::acquire(outQuerySolids, owner);
    try {
        for (long int i = 0; i < outQuerySolids.size(); ++i) {
            outQuerySolids.get(i)->beginVisibilityQueries();
        }
    }
    catch (...) {
        endVisibilityQueries(outQuerySolids, owner);
        outQuerySolids.clear();
        throw;
    }
}

void HiddenLineRenderer::endVisibilityQueries(
    java::ArrayList<PolyhedralBoundedSolid*>& querySolids,
    const void* owner)
{
    for (long int i = 0; i < querySolids.size(); ++i) {
        querySolids.get(i)->endVisibilityQueries();
    }
    _AppelQueryCacheOwners::release(querySolids, owner);
}

bool HiddenLineRenderer::isQueryingSolid(const PolyhedralBoundedSolid* solid)
{
    return _AppelQueryCacheOwners::isTaken(solid);
}

void HiddenLineRenderer::processEdgeRange(
    _AppelRenderGeneration& generation,
    int firstEdge,
    int endEdge,
    _AppelEdgeOutput& output)
{
    for (int i = firstEdge; i < endEdge; ++i) {
        _AppelEdgeCache& edge = *generation.cache.get(i);
        AppelEdgeDump* edgeDump =
            generation.collectDiagnostics ? createEdgeDump(edge) : 0;
        // Every cached edge is resolved through the quantitative
        // invisibility test, hidden ones included (see Java)
        switch (edge.edgeType) {
          case _AppelEdgeCache::HIDDEN_LINE:
          case _AppelEdgeCache::CONTOUR_LINE:
          case _AppelEdgeCache::VISIBLE_LINE:
            processLineToBeDrawn(generation.solids, edge, generation.camera,
                generation.projector, output.visibleContourLines,
                output.visibleNonContourLines, output.hiddenLines,
                generation.contourCache, edgeDump,
                generation.debugEdgeIndex, &output);
            break;
          default:
            break;
        }
        if (edgeDump != 0) {
            if (output.edgeDumps != 0) {
                output.edgeDumps->add(*edgeDump);
            }
            delete edgeDump;
        }
    }
}

void HiddenLineRenderer::processFreeLineSets(
    _AppelRenderGeneration& generation,
    const java::ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets)
{
    long int i;
    int j;

    for ( i = 0; i < inFreeLineSets.size(); i++ ) {
        Calligraphic3DBuffer* lines = inFreeLineSets.get(i);
        for ( j = 0; j < lines->getNumLines(); j++ ) {
            Vector3Dd end0;
            Vector3Dd end1;
            lines->get3DLine(j, end0, end1);
            _AppelEdgeCache freeLine;
            freeLine.setStart(end0);
            freeLine.setEnd(end1);
            freeLine.direction = freeLine.end.subtract(freeLine.start);
            freeLine.edgeType = _AppelEdgeCache::VISIBLE_LINE;
            // Not an edge of a solid (nor selectable by debugEdgeIndex)
            freeLine.edgeIndex = FREE_LINE_EDGE_INDEX;
            processFreeLineToBeDrawn(generation.solids, freeLine,
                generation.camera, generation.projector,
                outVisibleFreeLineSets.get(i), outHiddenFreeLineSets.get(i),
                generation.contourCache, generation.debugEdgeIndex);
        }
    }
}
