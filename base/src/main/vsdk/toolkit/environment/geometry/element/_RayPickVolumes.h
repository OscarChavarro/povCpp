#ifndef __RAY_PICK_VOLUMES__
#define __RAY_PICK_VOLUMES__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
class Geometry;
class Ray;
class RayBoundary;
class RayCrossingQuery;
class RayCrossingSink;
class RayHit;

/**
Ray queries of a geometry made of convex pick volumes (spheres around
points, capsules around segments), answered on the boundary of their union
(see `_RayPickIntervals`): the first hit is the first boundary at or after
`minT`, and every boundary in the query interval is an `Unclassified`
crossing. The surface index of a hit is the index of its volume.

Package-internal base of the curve and point geometries, which say what
their volumes are.
*/
class _RayPickVolumes {
protected:
    virtual ~_RayPickVolumes() {}

    virtual int getPickVolumeCount() const = 0;

    /**
    Interval of the line of the ray inside volume `index`.
    @return false when the line misses it
    */
    virtual bool pickInterval(int index, const Ray& ray, double* start, double* end) const = 0;

    /** Outward normal of volume `index` at point `p` of its border. */
    virtual Vector3Dd pickNormal(int index, const Vector3Dd& p) const = 0;

    /** @return true when the geometry can be queried */
    virtual bool isPickable() const = 0;

    RayFirstHitStatus queryPickFirstHit(const Geometry* owner, const Ray& ray,
        const RayCrossingQuery& query, RayHit* result, RayBoundary* boundary) const;
    RayFirstHitStatus queryPickSurfaceDetail(const Geometry* owner, const Ray& ray,
        const RayBoundary& boundary, RayHit* hit) const;
    RayCrossingSupport emitPickCrossings(const Geometry* owner, const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const;

private:
    /** Point and normal of the hit at `t` on volume `index`. */
    void fillDetail(int index, const Ray& ray, double t, bool normalReversed, RayHit* hit) const;
};

#endif
