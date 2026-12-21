#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossing.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSink.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickIntervals.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickVolumes.h"

namespace {

/// The union of the volumes along the line of the ray
void
collect(const Ray& ray, int count, const _RayPickVolumes& volumes,
    bool (_RayPickVolumes::*interval)(int, const Ray&, double*, double*) const, _RayPickIntervals& intervals)
{
    double start = 0;
    double end = 0;
    for ( int i = 0; i < count; i++ ) {
        if ( (volumes.*interval)(i, ray, &start, &end) ) {
            intervals.add(i, start, end);
        }
    }
    intervals.merge();
}

}

void
_RayPickVolumes::fillDetail(int index, const Ray& ray, double t, bool normalReversed, RayHit* hit) const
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
    Vector3Dd normal = pickNormal(index, p);
    if ( hit->needsNormal() && normal.length() > 0 ) {
        normal = normal.normalized();
        hit->normal = normalReversed ? normal.multiply(-1) : normal;
        hit->markDetailAvailable(RayHit::DETAIL_NORMAL);
    }
}

RayFirstHitStatus
_RayPickVolumes::queryPickFirstHit(const Geometry* owner, const Ray& ray,
    const RayCrossingQuery& query, RayHit* result, RayBoundary* boundary) const
{
    if ( result != nullptr ) {
        result->clear();
    }
    if ( boundary != nullptr ) {
        *boundary = RayBoundary();
    }
    RayFirstHitStatus status = _RayPickIntervals::validate(ray, query);
    if ( status != RayFirstHitStatus::Hit ) {
        return status;
    }
    if ( !isPickable() ) {
        return RayFirstHitStatus::InvalidInput;
    }
    _RayPickIntervals intervals;
    collect(ray, getPickVolumeCount(), *this, &_RayPickVolumes::pickInterval, intervals);
    for ( int k = 0; k < intervals.getBoundaryCount(); k++ ) {
        double t = intervals.getBoundary(k);
        if ( t < query.minT ) {
            continue;
        }
        if ( t > query.maxT ) {
            break;
        }
        if ( !java::Double::isFinite(t) ) {
            return RayFirstHitStatus::Indeterminate;
        }
        int index = intervals.getBoundaryOwner(k);
        if ( boundary != nullptr ) {
            *boundary = RayBoundary(t, owner, false, index);
        }
        if ( result != nullptr ) {
            result->setHitDistance(t);
            if ( result->shouldStoreRay() ) {
                result->setRay(ray.withT(t));
            }
            fillDetail(index, ray, t, false, result);
        }
        return RayFirstHitStatus::Hit;
    }
    return RayFirstHitStatus::Miss;
}

RayFirstHitStatus
_RayPickVolumes::queryPickSurfaceDetail(const Geometry* owner, const Ray& ray,
    const RayBoundary& boundary, RayHit* hit) const
{
    if ( hit != nullptr ) {
        hit->clear();
    }
    if ( hit == nullptr || boundary.geometry != owner || boundary.surfaceIndex < 0 ||
         boundary.surfaceIndex >= getPickVolumeCount() || !java::Double::isFinite(boundary.t) ) {
        return RayFirstHitStatus::InvalidInput;
    }
    if ( boundary.getInstanceCount() != 0 ) {
        return RayFirstHitStatus::Unsupported;
    }
    hit->setHitDistance(boundary.t);
    if ( hit->shouldStoreRay() ) {
        hit->setRay(ray.withT(boundary.t));
    }
    fillDetail((int)boundary.surfaceIndex, ray, boundary.t, boundary.normalReversed, hit);
    return RayFirstHitStatus::Hit;
}

RayCrossingSupport
_RayPickVolumes::emitPickCrossings(const Geometry* owner, const Ray& ray,
    const RayCrossingQuery& query, RayCrossingSink& sink) const
{
    RayFirstHitStatus status = _RayPickIntervals::validate(ray, query);
    if ( status == RayFirstHitStatus::Unsupported ) {
        return RayCrossingSupport::Unsupported;
    }
    if ( status != RayFirstHitStatus::Hit || !isPickable() ) {
        return RayCrossingSupport::InvalidInput;
    }
    _RayPickIntervals intervals;
    collect(ray, getPickVolumeCount(), *this, &_RayPickVolumes::pickInterval, intervals);
    for ( int k = 0; k < intervals.getBoundaryCount(); k++ ) {
        if ( !java::Double::isFinite(intervals.getBoundary(k)) ) {
            return RayCrossingSupport::Indeterminate;
        }
    }
    for ( int k = 0; k < intervals.getBoundaryCount(); k++ ) {
        double t = intervals.getBoundary(k);
        if ( t >= query.minT && t <= query.maxT ) {
            RayCrossing event(t, owner, RayCrossing::Kind::Unclassified);
            event.surfaceIndex = intervals.getBoundaryOwner(k);
            sink.crossing(event);
        }
    }
    return RayCrossingSupport::Supported;
}
