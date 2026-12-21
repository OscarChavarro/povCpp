#ifndef __RAY_PICK_INTERVALS__
#define __RAY_PICK_INTERVALS__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
class Ray;
class RayCrossingQuery;

/**
Where the line of a ray is inside a union of convex pick volumes (the
spheres around points, the capsules around segments) that give curves and
points a thickness for ray queries. Each volume meets the line in one
interval of its parameter; the boundaries of their union are the points
where the line enters or leaves the union, each one owned by the volume
whose interval ends there.

Package-internal helper of the curve and point geometries.
*/
class _RayPickIntervals {
private:
    java::ArrayList<double> starts;
    java::ArrayList<double> ends;
    java::ArrayList<int> owners;
    java::ArrayList<double> boundaries;
    java::ArrayList<int> boundaryOwners;

public:
    _RayPickIntervals();

    /**
    Interval of the line of the ray inside the sphere.
    @return false when the line misses it
    */
    static bool sphere(const Ray& ray, const Vector3Dd& center, double radius,
        double* start, double* end);

    /**
    Interval of the line of the ray inside the capsule of the given radius
    around segment a-b (a cylinder and two half spheres; a sphere when the
    segment has no length).
    @return false when the line misses it
    */
    static bool capsule(const Ray& ray, const Vector3Dd& a, const Vector3Dd& b,
        double radius, double* start, double* end);

    /**
    @return `Hit` when the query can be answered, else why not
    */
    static RayFirstHitStatus validate(const Ray& ray, const RayCrossingQuery& query);

    /** Adds the interval of volume `owner`. */
    void add(int owner, double start, double end);

    /** Computes the boundaries of the union of the intervals added. */
    void merge();

    int getBoundaryCount() const;
    double getBoundary(int index) const;
    int getBoundaryOwner(int index) const;
};

#endif
