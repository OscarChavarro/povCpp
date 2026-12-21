#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickIntervals.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"

PointCloud::PointCloud(const java::ArrayList<Vector3Dd>& points,
    const java::ArrayList<ColorRgb>& colors, double pickRadius) :
    points(points), colors(colors), pickRadius(pickRadius),
    valid(pickRadius > 0 && java::Double::isFinite(pickRadius) && points.size() > 0 &&
        (colors.size() == 0 || colors.size() == points.size()))
{
    for ( long i = 0; valid && i < points.size(); i++ ) {
        const Vector3Dd& v = points.get(i);
        valid = java::Double::isFinite(v.x()) && java::Double::isFinite(v.y()) &&
            java::Double::isFinite(v.z());
    }
    for ( long i = 0; valid && i < points.size(); i++ ) {
        const Vector3Dd& v = points.get(i);
        Vector3Dd low(v.x() - pickRadius, v.y() - pickRadius, v.z() - pickRadius);
        Vector3Dd high(v.x() + pickRadius, v.y() + pickRadius, v.z() + pickRadius);
        minimum = i == 0 ? low : Vector3Dd(java::Math::min(minimum.x(), low.x()),
            java::Math::min(minimum.y(), low.y()), java::Math::min(minimum.z(), low.z()));
        maximum = i == 0 ? high : Vector3Dd(java::Math::max(maximum.x(), high.x()),
            java::Math::max(maximum.y(), high.y()), java::Math::max(maximum.z(), high.z()));
    }
}

const java::ArrayList<Vector3Dd>& PointCloud::getPoints() const { return points; }
const java::ArrayList<ColorRgb>& PointCloud::getColors() const { return colors; }
double PointCloud::getPickRadius() const { return pickRadius; }
bool PointCloud::isValid() const { return valid; }

int PointCloud::getPickVolumeCount() const { return (int)points.size(); }
bool PointCloud::isPickable() const { return valid; }

bool
PointCloud::pickInterval(int index, const Ray& ray, double* start, double* end) const
{
    return _RayPickIntervals::sphere(ray, points.get(index), pickRadius, start, end);
}

Vector3Dd
PointCloud::pickNormal(int index, const Vector3Dd& p) const
{
    return p.subtract(points.get(index));
}

bool
PointCloud::doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const
{
    RayHit local;
    return queryFirstHit(inRay,
        RayCrossingQuery(VSDK::EPSILON, java::Double::POSITIVE_INFINITY),
        outHit != nullptr ? outHit : &local) == RayFirstHitStatus::Hit;
}

void
PointCloud::doExtraInformation(const Ray& inRay, double inT, RayHit* outHit) const
{
    if ( outHit != nullptr ) {
        queryFirstHit(inRay, RayCrossingQuery(inT, inT), outHit);
    }
}

RayCrossingSupport
PointCloud::emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
    RayCrossingSink& sink) const
{
    return emitPickCrossings(this, ray, query, sink);
}

RayFirstHitStatus
PointCloud::queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
    RayHit* result, RayBoundary* boundary) const
{
    return queryPickFirstHit(this, ray, query, result, boundary);
}

RayFirstHitStatus
PointCloud::querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
    RayHit* hit) const
{
    return queryPickSurfaceDetail(this, ray, boundary, hit);
}

void
PointCloud::getBounds(GeometryBounds& result) const
{
    if ( !valid || !result.setFinite(minimum, maximum) ) {
        result.setIndeterminate();
    }
}

double*
PointCloud::getMinMax() const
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
PointCloud::copyGeometry() const
{
    return new PointCloud(points, colors, pickRadius);
}

PolyhedralBoundedSolid*
PointCloud::exportToPolyhedralBoundedSolid() const
{
    if ( !valid ) {
        return nullptr;
    }
    PolyhedralBoundedSolid* solid = new PolyhedralBoundedSolid();
    for ( int i = 0; i < (int)points.size(); i++ ) {
        PolyhedralBoundedSolidEulerOperators::mvfs(solid, points.get(i), i + 1, i + 1);
    }
    return solid;
}
