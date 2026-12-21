#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickIntervals.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/media/Calligraphic3DBuffer.h"

PolylineSet::PolylineSet(const java::ArrayList<Vector3Dd>& points,
    const java::ArrayList<java::ArrayList<int> >& polylines,
    const java::ArrayList<ColorRgb>& colors, bool colorPerVertex,
    double pickRadius) :
    points(points), polylines(polylines), colors(colors),
    colorPerVertex(colorPerVertex), pickRadius(pickRadius),
    valid(isValid(points, polylines, colors, colorPerVertex, pickRadius))
{
    if ( !valid ) {
        return;
    }
    for ( long p = 0; p < polylines.size(); p++ ) {
        const java::ArrayList<int>& line = polylines.get(p);
        if ( line.size() == 1 ) {
            // A single point: a segment of no length, picked as a sphere
            segmentStarts.add(line.get(0));
            segmentEnds.add(line.get(0));
        }
        for ( long j = 0; j + 1 < line.size(); j++ ) {
            segmentStarts.add(line.get(j));
            segmentEnds.add(line.get(j + 1));
        }
        for ( long j = 0; j < line.size(); j++ ) {
            const Vector3Dd& v = points.get(line.get(j));
            Vector3Dd low(v.x() - pickRadius, v.y() - pickRadius, v.z() - pickRadius);
            Vector3Dd high(v.x() + pickRadius, v.y() + pickRadius, v.z() + pickRadius);
            bool first = p == 0 && j == 0;
            minimum = first ? low : Vector3Dd(java::Math::min(minimum.x(), low.x()),
                java::Math::min(minimum.y(), low.y()), java::Math::min(minimum.z(), low.z()));
            maximum = first ? high : Vector3Dd(java::Math::max(maximum.x(), high.x()),
                java::Math::max(maximum.y(), high.y()), java::Math::max(maximum.z(), high.z()));
        }
    }
}

bool
PolylineSet::isValid(const java::ArrayList<Vector3Dd>& points,
    const java::ArrayList<java::ArrayList<int> >& polylines,
    const java::ArrayList<ColorRgb>& colors, bool colorPerVertex,
    double pickRadius)
{
    if ( !(pickRadius > 0) || !java::Double::isFinite(pickRadius) || polylines.size() == 0 ) {
        return false;
    }
    long expectedColors = colorPerVertex ? points.size() : polylines.size();
    if ( colors.size() != 0 && colors.size() != expectedColors ) {
        return false;
    }
    for ( long p = 0; p < polylines.size(); p++ ) {
        const java::ArrayList<int>& line = polylines.get(p);
        if ( line.size() == 0 ) {
            return false;
        }
        for ( long j = 0; j < line.size(); j++ ) {
            if ( line.get(j) < 0 || line.get(j) >= points.size() ) {
                return false;
            }
        }
    }
    for ( long i = 0; i < points.size(); i++ ) {
        const Vector3Dd& v = points.get(i);
        if ( !java::Double::isFinite(v.x()) || !java::Double::isFinite(v.y()) ||
             !java::Double::isFinite(v.z()) ) {
            return false;
        }
    }
    return true;
}

const java::ArrayList<Vector3Dd>& PolylineSet::getPoints() const { return points; }
const java::ArrayList<java::ArrayList<int> >& PolylineSet::getPolylines() const { return polylines; }
const java::ArrayList<ColorRgb>& PolylineSet::getColors() const { return colors; }
bool PolylineSet::isColorPerVertex() const { return colorPerVertex; }
double PolylineSet::getPickRadius() const { return pickRadius; }
int PolylineSet::getSegmentCount() const { return (int)segmentStarts.size(); }
bool PolylineSet::isValid() const { return valid; }

int PolylineSet::getPickVolumeCount() const { return (int)segmentStarts.size(); }
bool PolylineSet::isPickable() const { return valid; }

bool
PolylineSet::pickInterval(int index, const Ray& ray, double* start, double* end) const
{
    return _RayPickIntervals::capsule(ray, points.get(segmentStarts.get(index)),
        points.get(segmentEnds.get(index)), pickRadius, start, end);
}

Vector3Dd
PolylineSet::pickNormal(int index, const Vector3Dd& p) const
{
    // From the nearest point of the segment
    const Vector3Dd& a = points.get(segmentStarts.get(index));
    const Vector3Dd& b = points.get(segmentEnds.get(index));
    Vector3Dd axis = b.subtract(a);
    double lengthSquared = axis.dotProduct(axis);
    double s = lengthSquared > 0 ? p.subtract(a).dotProduct(axis) / lengthSquared : 0;
    s = s < 0 ? 0 : s > 1 ? 1 : s;
    return p.subtract(a.add(axis.multiply(s)));
}

bool
PolylineSet::doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const
{
    RayHit local;
    return queryFirstHit(inRay,
        RayCrossingQuery(VSDK::EPSILON, java::Double::POSITIVE_INFINITY),
        outHit != nullptr ? outHit : &local) == RayFirstHitStatus::Hit;
}

void
PolylineSet::doExtraInformation(const Ray& inRay, double inT, RayHit* outHit) const
{
    if ( outHit != nullptr ) {
        queryFirstHit(inRay, RayCrossingQuery(inT, inT), outHit);
    }
}

RayCrossingSupport
PolylineSet::emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
    RayCrossingSink& sink) const
{
    return emitPickCrossings(this, ray, query, sink);
}

RayFirstHitStatus
PolylineSet::queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
    RayHit* result, RayBoundary* boundary) const
{
    return queryPickFirstHit(this, ray, query, result, boundary);
}

RayFirstHitStatus
PolylineSet::querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
    RayHit* hit) const
{
    return queryPickSurfaceDetail(this, ray, boundary, hit);
}

void
PolylineSet::getBounds(GeometryBounds& result) const
{
    if ( !valid || !result.setFinite(minimum, maximum) ) {
        result.setIndeterminate();
    }
}

double*
PolylineSet::getMinMax() const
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

Geometry*
PolylineSet::copyGeometry() const
{
    return new PolylineSet(points, polylines, colors, colorPerVertex, pickRadius);
}

Calligraphic3DBuffer*
PolylineSet::exportToCalligraphic3DBuffer()
{
    Calligraphic3DBuffer* lines = new Calligraphic3DBuffer();
    for ( int i = 0; i < getSegmentCount(); i++ ) {
        if ( segmentStarts.get(i) != segmentEnds.get(i) ) {
            lines->add3DLine(points.get(segmentStarts.get(i)), points.get(segmentEnds.get(i)));
        }
    }
    return lines;
}

PolyhedralBoundedSolid*
PolylineSet::exportToPolyhedralBoundedSolid() const
{
    if ( !valid ) {
        return nullptr;
    }
    PolyhedralBoundedSolid* solid = new PolyhedralBoundedSolid();
    int vertexId = 0;
    int faceId = 0;
    for ( long p = 0; p < polylines.size(); p++ ) {
        const java::ArrayList<int>& line = polylines.get(p);
        // Closed: 3 or more points and back to the first one
        bool closed = line.size() >= 4 && line.get(0) == line.get(line.size() - 1);
        long corners = closed ? line.size() - 1 : line.size();
        int face = ++faceId;
        int first = ++vertexId;
        PolyhedralBoundedSolidEulerOperators::mvfs(solid, points.get(line.get(0)), first, face);
        for ( long j = 1; j < corners; j++ ) {
            vertexId++;
            PolyhedralBoundedSolidEulerOperators::smev(solid, face, vertexId - 1, vertexId,
                points.get(line.get(j)));
        }
        if ( closed ) {
            PolyhedralBoundedSolidEulerOperators::smef(solid, face, vertexId, first, ++faceId);
        }
    }
    return solid;
}
