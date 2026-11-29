#ifndef __SURFACE_RAY_INTERSECTION__
#define __SURFACE_RAY_INTERSECTION__

class Geometry;
class Ray;
class RayHit;
class RayQueryWorkspace;

class SurfaceRayIntersection {
public:
    static bool doIntersectionFirstHit(Geometry* geometry, const Ray& inRay, RayHit* outHit);
    /** The query with the scratch of the calling thread, or nullptr */
    static bool doIntersectionFirstHit(Geometry* geometry, const Ray& inRay, RayHit* outHit,
        RayQueryWorkspace* workspace);
};

#endif
