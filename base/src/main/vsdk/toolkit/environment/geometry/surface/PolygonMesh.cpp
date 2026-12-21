//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [HORM2006] Hormann Kai, Floater Michael S. "Mean value coordinates for  =
//=     arbitrary planar polygons", ACM Transactions on Graphics 25(4),     =
//=     2006.                                                               =

#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossing.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSink.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.h"

PolygonMesh::PolygonMesh(const java::ArrayList<Vector3Dd>& positions,
    const java::ArrayList<java::ArrayList<int> >& faces) :
    PolygonMesh(positions, faces, java::ArrayList<Vector3Dd>(),
        java::ArrayList<ColorRgb>(), java::ArrayList<Vector2Dd>(), false, false,
        0.0)
{
}

PolygonMesh::PolygonMesh(const java::ArrayList<Vector3Dd>& positions,
    const java::ArrayList<java::ArrayList<int> >& faces,
    const java::ArrayList<Vector3Dd>& normals,
    const java::ArrayList<ColorRgb>& colors,
    const java::ArrayList<Vector2Dd>& uvs,
    bool convex, bool solid, double creaseAngle) :
    positions(positions), faces(faces), normals(normals), colors(colors),
    uvs(uvs), convex(convex), solid(solid), creaseAngle(creaseAngle),
    valid(false)
{
    computeDerivedData();
}

void
PolygonMesh::computeDerivedData()
{
    long n = positions.size();
    valid = (normals.size() == 0 || normals.size() == n) &&
        (colors.size() == 0 || colors.size() == n) &&
        (uvs.size() == 0 || uvs.size() == n);
    bool first = true;
    for ( long f = 0; f < faces.size(); f++ ) {
        const java::ArrayList<int>& face = faces.get(f);
        // Newell's normal, right for any planar polygon, convex or not
        double nx = 0;
        double ny = 0;
        double nz = 0;
        bool faceValid = face.size() >= 3;
        for ( long i = 0; faceValid && i < face.size(); i++ ) {
            int a = face.get(i);
            int b = face.get((i + 1) % face.size());
            if ( a < 0 || a >= n || b < 0 || b >= n ) {
                faceValid = false;
                break;
            }
            Vector3Dd p = positions.get(a);
            Vector3Dd q = positions.get(b);
            nx += (p.y() - q.y()) * (p.z() + q.z());
            ny += (p.z() - q.z()) * (p.x() + q.x());
            nz += (p.x() - q.x()) * (p.y() + q.y());
            if ( first ) {
                minimum = p;
                maximum = p;
                first = false;
            }
            minimum = Vector3Dd(java::Math::min(minimum.x(), p.x()),
                java::Math::min(minimum.y(), p.y()), java::Math::min(minimum.z(), p.z()));
            maximum = Vector3Dd(java::Math::max(maximum.x(), p.x()),
                java::Math::max(maximum.y(), p.y()), java::Math::max(maximum.z(), p.z()));
        }
        valid = valid && faceValid;
        Vector3Dd normal(nx, ny, nz);
        double length = normal.length();
        faceNormals.add(faceValid && length > 0 && java::Double::isFinite(length) ?
            normal.multiply(1.0 / length) : Vector3Dd(0, 0, 0));
    }
}

int PolygonMesh::getVertexCount() const { return (int)positions.size(); }
int PolygonMesh::getFaceCount() const { return (int)faces.size(); }
Vector3Dd PolygonMesh::getPosition(int vertex) const { return positions.get(vertex); }
const java::ArrayList<int>& PolygonMesh::getFace(int face) const { return faces.get(face); }
bool PolygonMesh::hasNormals() const { return normals.size() > 0; }
bool PolygonMesh::hasColors() const { return colors.size() > 0; }
bool PolygonMesh::hasUvs() const { return uvs.size() > 0; }
Vector3Dd PolygonMesh::getNormal(int vertex) const { return normals.get(vertex); }
ColorRgb PolygonMesh::getColor(int vertex) const { return colors.get(vertex); }
Vector2Dd PolygonMesh::getUv(int vertex) const { return uvs.get(vertex); }
bool PolygonMesh::isConvex() const { return convex; }
bool PolygonMesh::isSolid() const { return solid; }
double PolygonMesh::getCreaseAngle() const { return creaseAngle; }
bool PolygonMesh::isValid() const { return valid; }

Geometry*
PolygonMesh::copyGeometry() const
{
    return new PolygonMesh(positions, faces, normals, colors, uvs, convex,
        solid, creaseAngle);
}

//= Faces ================================================================

bool
PolygonMesh::containsPoint(int face, const Vector3Dd& p) const
{
    const java::ArrayList<int>& indexes = faces.get(face);
    Vector3Dd normal = faceNormals.get(face);
    // Coordinates on the plane most parallel to the face
    double ax = java::Math::abs(normal.x());
    double ay = java::Math::abs(normal.y());
    double az = java::Math::abs(normal.z());
    int dropped = ax >= ay && ax >= az ? 0 : ay >= az ? 1 : 2;
    double px = dropped == 0 ? p.y() : p.x();
    double py = dropped == 2 ? p.y() : p.z();
    double tolerance = VSDK::EPSILON * (1.0 + java::Math::abs(px) + java::Math::abs(py));
    bool inside = false;
    long k = indexes.size();

    for ( long i = 0, j = k - 1; i < k; j = i++ ) {
        Vector3Dd a = positions.get(indexes.get(i));
        Vector3Dd b = positions.get(indexes.get(j));
        double xi = dropped == 0 ? a.y() : a.x();
        double yi = dropped == 2 ? a.y() : a.z();
        double xj = dropped == 0 ? b.y() : b.x();
        double yj = dropped == 2 ? b.y() : b.z();

        // On the edge: included, so neighbouring faces leave no gap
        double ex = xj - xi;
        double ey = yj - yi;
        double lengthSquared = ex * ex + ey * ey;
        double s = lengthSquared > 0 ? ((px - xi) * ex + (py - yi) * ey) / lengthSquared : 0;
        s = s < 0 ? 0 : s > 1 ? 1 : s;
        double dx = xi + s * ex - px;
        double dy = yi + s * ey - py;
        if ( dx * dx + dy * dy <= tolerance * tolerance ) {
            return true;
        }
        if ( (yi > py) != (yj > py) && px < ex * (py - yi) / ey + xi ) {
            inside = !inside;
        }
    }
    return inside;
}

bool
PolygonMesh::faceHit(int face, const Ray& ray, double minT, double maxT,
    double& t) const
{
    Vector3Dd normal = faceNormals.get(face);
    double denominator = normal.dotProduct(ray.getDirection());
    // A ray on the plane of the face does not cross it
    if ( denominator == 0 || (normal.x() == 0 && normal.y() == 0 && normal.z() == 0) ) {
        return false;
    }
    Vector3Dd p0 = positions.get(faces.get(face).get(0));
    t = normal.dotProduct(p0.subtract(ray.getOrigin())) / denominator;
    if ( !(t >= minT && t <= maxT) ) {
        return false;
    }
    return containsPoint(face, ray.getOrigin().add(ray.getDirection().multiply(t)));
}

void
PolygonMesh::meanValueWeights(int face, const Vector3Dd& p,
    java::ArrayList<double>& weights) const
{
    const java::ArrayList<int>& indexes = faces.get(face);
    Vector3Dd normal = faceNormals.get(face);
    int k = (int)indexes.size();
    java::ArrayList<Vector3Dd> s;
    java::ArrayList<double> r;
    java::ArrayList<double> area;
    java::ArrayList<double> dot;

    weights.clear();
    for ( int i = 0; i < k; i++ ) {
        weights.add(0.0);
        s.add(positions.get(indexes.get(i)).subtract(p));
        r.add(s.get(i).length());
    }
    for ( int i = 0; i < k; i++ ) {
        if ( r.get(i) == 0 ) {
            weights.set(i, 1.0);
            return;
        }
    }
    for ( int i = 0; i < k; i++ ) {
        int j = (i + 1) % k;
        area.add(s.get(i).crossProduct(s.get(j)).dotProduct(normal) / 2.0);
        dot.add(s.get(i).dotProduct(s.get(j)));
        // On the edge from vertex i to j: linear between both
        if ( area.get(i) == 0 && dot.get(i) < 0 ) {
            weights.set(i, r.get(j) / (r.get(i) + r.get(j)));
            weights.set(j, r.get(i) / (r.get(i) + r.get(j)));
            return;
        }
    }
    double total = 0;
    for ( int i = 0; i < k; i++ ) {
        int previous = (i + k - 1) % k;
        int next = (i + 1) % k;
        double w = 0;
        if ( area.get(previous) != 0 ) {
            w += (r.get(previous) - dot.get(previous) / r.get(i)) / area.get(previous);
        }
        if ( area.get(i) != 0 ) {
            w += (r.get(next) - dot.get(i) / r.get(i)) / area.get(i);
        }
        weights.set(i, w);
        total += w;
    }
    for ( int i = 0; i < k; i++ ) {
        weights.set(i, total != 0 ? weights.get(i) / total : 1.0 / k);
    }
}

void
PolygonMesh::fillDetail(const Ray& ray, double t, int face,
    bool normalReversed, RayHit* hit) const
{
    if ( hit == nullptr || !hit->needsAnySurfaceData() ) {
        return;
    }
    hit->beginDetailEvaluation();
    Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(t));
    if ( hit->needsPoint() ) {
        hit->point = p;
        hit->markDetailAvailable(RayHit::DETAIL_POINT);
    }
    java::ArrayList<double> weights;
    bool interpolate = (hit->needsNormal() && hasNormals()) ||
        (hit->needsTextureCoordinates() && hasUvs());
    if ( interpolate ) {
        meanValueWeights(face, p, weights);
    }
    const java::ArrayList<int>& indexes = faces.get(face);
    if ( hit->needsNormal() ) {
        Vector3Dd normal = faceNormals.get(face);
        if ( hasNormals() ) {
            Vector3Dd sum(0, 0, 0);
            for ( long i = 0; i < indexes.size(); i++ ) {
                sum = sum.add(normals.get(indexes.get(i)).multiply(weights.get(i)));
            }
            normal = sum.length() > 0 ? sum.normalized() : normal;
        }
        if ( normal.length() > 0 && java::Double::isFinite(normal.length()) ) {
            hit->normal = normalReversed ? normal.multiply(-1) : normal;
            hit->markDetailAvailable(RayHit::DETAIL_NORMAL);
        }
    }
    if ( hit->needsTextureCoordinates() && hasUvs() ) {
        double u = 0;
        double v = 0;
        for ( long i = 0; i < indexes.size(); i++ ) {
            u += uvs.get(indexes.get(i)).x * weights.get(i);
            v += uvs.get(indexes.get(i)).y * weights.get(i);
        }
        if ( java::Double::isFinite(u) && java::Double::isFinite(v) ) {
            hit->u = u;
            hit->v = v;
            hit->markDetailAvailable(RayHit::DETAIL_UV);
        }
    }
}

//= Ray queries ==========================================================

RayFirstHitStatus
PolygonMesh::validateQuery(const Ray& ray, const RayCrossingQuery& query) const
{
    const Vector3Dd& p = ray.getOrigin();
    const Vector3Dd& d = ray.getDirection();
    if ( java::Double::isNaN(query.minT) || java::Double::isNaN(query.maxT) ||
         query.minT > query.maxT ||
         !java::Double::isFinite(query.minimumChordSquared) ||
         query.minimumChordSquared < 0 ||
         java::Double::isNaN(query.minimumExteriorApproach) ||
         !java::Double::isFinite(p.x()) || !java::Double::isFinite(p.y()) ||
         !java::Double::isFinite(p.z()) || !java::Double::isFinite(d.x()) ||
         !java::Double::isFinite(d.y()) || !java::Double::isFinite(d.z()) ||
         (d.x() == 0 && d.y() == 0 && d.z() == 0) || !valid ) {
        return RayFirstHitStatus::InvalidInput;
    }
    if ( query.minimumChordSquared != 0 ||
         query.minimumExteriorApproach != java::Double::NEGATIVE_INFINITY ) {
        return RayFirstHitStatus::Unsupported;
    }
    return RayFirstHitStatus::Hit;
}

bool
PolygonMesh::doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const
{
    RayHit local;
    RayFirstHitStatus status = queryFirstHit(inRay,
        RayCrossingQuery(VSDK::EPSILON, java::Double::POSITIVE_INFINITY),
        outHit != nullptr ? outHit : &local);
    return status == RayFirstHitStatus::Hit;
}

void
PolygonMesh::doExtraInformation(const Ray& inRay, double inT,
    RayHit* outHit) const
{
    if ( outHit == nullptr || !valid ) {
        return;
    }
    double t = 0;
    for ( int face = 0; face < (int)faces.size(); face++ ) {
        if ( faceHit(face, inRay, inT, inT, t) ) {
            fillDetail(inRay, t, face, false, outHit);
            return;
        }
    }
}

RayCrossingSupport
PolygonMesh::emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
    RayCrossingSink& sink) const
{
    RayFirstHitStatus status = validateQuery(ray, query);
    if ( status == RayFirstHitStatus::Unsupported ) {
        return RayCrossingSupport::Unsupported;
    }
    if ( status != RayFirstHitStatus::Hit ) {
        return RayCrossingSupport::InvalidInput;
    }
    java::ArrayList<double> depths;
    java::ArrayList<int> hitFaces;
    double t = 0;
    for ( int face = 0; face < (int)faces.size(); face++ ) {
        if ( !faceHit(face, ray, query.minT, query.maxT, t) ) {
            continue;
        }
        if ( !java::Double::isFinite(t) ) {
            return RayCrossingSupport::Indeterminate;
        }
        long at = 0;
        while ( at < depths.size() && depths.get(at) <= t ) {
            at++;
        }
        depths.add(at, t);
        hitFaces.add(at, face);
    }
    for ( long i = 0; i < depths.size(); i++ ) {
        RayCrossing event(depths.get(i), this, RayCrossing::Kind::Unclassified);
        event.surfaceIndex = hitFaces.get(i);
        sink.crossing(event);
    }
    return RayCrossingSupport::Supported;
}

RayFirstHitStatus
PolygonMesh::queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
    RayHit* result, RayBoundary* boundary) const
{
    if ( result != nullptr ) {
        result->clear();
    }
    if ( boundary != nullptr ) {
        *boundary = RayBoundary();
    }
    RayFirstHitStatus status = validateQuery(ray, query);
    if ( status != RayFirstHitStatus::Hit ) {
        return status;
    }
    int best = -1;
    double bestT = 0;
    double t = 0;
    for ( int face = 0; face < (int)faces.size(); face++ ) {
        if ( faceHit(face, ray, query.minT, query.maxT, t) &&
             (best < 0 || t < bestT) ) {
            best = face;
            bestT = t;
        }
    }
    if ( best < 0 ) {
        return RayFirstHitStatus::Miss;
    }
    if ( !java::Double::isFinite(bestT) ) {
        return RayFirstHitStatus::Indeterminate;
    }
    if ( boundary != nullptr ) {
        *boundary = RayBoundary(bestT, this, false, best);
    }
    if ( result != nullptr ) {
        result->setHitDistance(bestT);
        if ( result->shouldStoreRay() ) {
            result->setRay(ray.withT(bestT));
        }
        fillDetail(ray, bestT, best, false, result);
    }
    return RayFirstHitStatus::Hit;
}

RayFirstHitStatus
PolygonMesh::querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
    RayHit* hit) const
{
    if ( hit != nullptr ) {
        hit->clear();
    }
    if ( hit == nullptr || boundary.geometry != this ||
         boundary.surfaceIndex < 0 || boundary.surfaceIndex >= faces.size() ||
         !java::Double::isFinite(boundary.t) ) {
        return RayFirstHitStatus::InvalidInput;
    }
    if ( boundary.getInstanceCount() != 0 ) {
        return RayFirstHitStatus::Unsupported;
    }
    RayFirstHitStatus status = validateQuery(ray,
        RayCrossingQuery(boundary.t, boundary.t));
    if ( status != RayFirstHitStatus::Hit ) {
        return status;
    }
    int face = (int)boundary.surfaceIndex;
    double t = 0;
    if ( !faceHit(face, ray, boundary.t, boundary.t, t) ) {
        return RayFirstHitStatus::Miss;
    }
    hit->setHitDistance(t);
    if ( hit->shouldStoreRay() ) {
        hit->setRay(ray.withT(t));
    }
    fillDetail(ray, t, face, boundary.normalReversed, hit);
    return RayFirstHitStatus::Hit;
}

//= Bounds ===============================================================

void
PolygonMesh::getBounds(GeometryBounds& result) const
{
    if ( !valid ) {
        result.setIndeterminate();
    }
    else if ( faces.size() == 0 ) {
        result.setEmpty();
    }
    else if ( !result.setFinite(minimum, maximum) ) {
        result.setIndeterminate();
    }
}

double*
PolygonMesh::getMinMax() const
{
    double* m = new double[6];
    m[0] = minimum.x();
    m[1] = minimum.y();
    m[2] = minimum.z();
    m[3] = maximum.x();
    m[4] = maximum.y();
    m[5] = maximum.z();
    return m;
}

//= Boundary representation ==============================================

bool
PolygonMesh::closedPolygonMesh(java::ArrayList<Vector3Dd>& outPositions,
    java::ArrayList<java::ArrayList<int> >& outFaces) const
{
    long n = positions.size();
    java::HashMap<long, int> directed;

    for ( long f = 0; f < faces.size(); f++ ) {
        const java::ArrayList<int>& face = faces.get(f);
        for ( long i = 0; i < face.size(); i++ ) {
            int a = face.get(i);
            int b = face.get((i + 1) % face.size());
            // A repeated directed edge: two faces on one side, or a face
            // folded on itself
            if ( a == b || directed.containsKey(a * n + b) ) {
                return false;
            }
            directed.put(a * n + b, (int)f);
        }
    }

    // The border: directed edges without their reverse
    java::ArrayList<bool> onBorder;
    bool closed = true;
    for ( long v = 0; v < n; v++ ) {
        onBorder.add(false);
    }
    for ( long f = 0; f < faces.size(); f++ ) {
        const java::ArrayList<int>& face = faces.get(f);
        for ( long i = 0; i < face.size(); i++ ) {
            int a = face.get(i);
            int b = face.get((i + 1) % face.size());
            if ( !directed.containsKey(b * n + a) ) {
                onBorder.set(a, true);
                onBorder.set(b, true);
                closed = false;
            }
        }
    }
    outPositions = positions;
    outFaces = faces;
    if ( closed ) {
        return true;
    }

    // The back sheet: its own copy of the inner vertices, and a middle
    // vertex on each chord
    java::ArrayList<int> back;
    for ( long v = 0; v < n; v++ ) {
        if ( onBorder.get(v) ) {
            back.add((int)v);
        }
        else {
            back.add((int)outPositions.size());
            outPositions.add(positions.get(v));
        }
    }
    java::HashMap<long, int> middles;
    for ( long f = 0; f < faces.size(); f++ ) {
        const java::ArrayList<int>& face = faces.get(f);
        java::ArrayList<int> reversed;
        for ( long i = face.size() - 1; i >= 0; i-- ) {
            int a = face.get(i);
            int b = face.get((i + face.size() - 1) % face.size());
            reversed.add(back.get(a));
            bool chord = onBorder.get(a) && onBorder.get(b) &&
                directed.containsKey(a * n + b) && directed.containsKey(b * n + a);
            if ( chord ) {
                long key = a < b ? a * n + b : b * n + a;
                if ( !middles.containsKey(key) ) {
                    middles.put(key, (int)outPositions.size());
                    outPositions.add(positions.get(a).add(positions.get(b)).multiply(0.5));
                }
                reversed.add(*middles.get(key));
            }
        }
        outFaces.add(reversed);
    }
    return true;
}

PolyhedralBoundedSolid*
PolygonMesh::exportToPolyhedralBoundedSolid() const
{
    if ( !valid || faces.size() == 0 ) {
        return nullptr;
    }
    java::ArrayList<Vector3Dd> meshPositions;
    java::ArrayList<java::ArrayList<int> > meshFaces;
    if ( !closedPolygonMesh(meshPositions, meshFaces) ) {
        return nullptr;
    }
    try {
        return PolyhedralBoundedSolidMeshConstructions::createFromPolygonMesh(
            meshPositions, meshFaces);
    }
    catch ( const java::IllegalArgumentException& ) {
        return nullptr;
    }
    catch ( const java::IllegalStateException& ) {
        return nullptr;
    }
}
