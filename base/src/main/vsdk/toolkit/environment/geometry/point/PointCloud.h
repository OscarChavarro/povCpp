#ifndef __POINT_CLOUD__
#define __POINT_CLOUD__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickVolumes.h"
class PolyhedralBoundedSolid;

/**
A set of points, with a color each or none, as the VRML 97 `PointSet`
(6.36).

A point has no size: for ray queries each one is the sphere of radius
`pickRadius` around it. A ray hits the boundary of the union of the
spheres, with the normal of the sphere it hits; the surface index of a hit
is the index of its point. The bounds include the spheres.

The boundary representation has one shell per point, each one a single
vertex (`mvfs`). The cloud is immutable.
*/
class PointCloud : public Geometry, private _RayPickVolumes {
private:
    java::ArrayList<Vector3Dd> points;
    java::ArrayList<ColorRgb> colors;
    double pickRadius;
    bool valid;
    Vector3Dd minimum;
    Vector3Dd maximum;

    virtual int getPickVolumeCount() const override;
    virtual bool pickInterval(int index, const Ray& ray, double* start, double* end) const override;
    virtual Vector3Dd pickNormal(int index, const Vector3Dd& p) const override;
    virtual bool isPickable() const override;

public:
    /**
    @param colors one per point, or empty for none
    @param pickRadius size of the points for ray queries, positive
    */
    PointCloud(const java::ArrayList<Vector3Dd>& points,
        const java::ArrayList<ColorRgb>& colors, double pickRadius);
    virtual ~PointCloud() override {}

    const java::ArrayList<Vector3Dd>& getPoints() const;
    const java::ArrayList<ColorRgb>& getColors() const;
    double getPickRadius() const;

    /**
    @return false when the cloud has no points, a point is not finite, the
    colors do not match or the pick radius is not positive; then its bounds
    are indeterminate and it has no hits
    */
    bool isValid() const;

    virtual bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const override;
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outHit) const override;
    virtual RayCrossingSupport emitRayCrossings(const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const override;
    virtual RayFirstHitStatus queryFirstHit(const Ray& ray,
        const RayCrossingQuery& query, RayHit* result,
        RayBoundary* boundary = nullptr) const override;
    virtual RayFirstHitStatus querySurfaceDetail(const Ray& ray,
        const RayBoundary& boundary, RayHit* hit) const override;
    virtual void getBounds(GeometryBounds& result) const override;
    virtual double* getMinMax() const override;
    virtual Geometry* copyGeometry() const override;

    /**
    @return the boundary representation (see the class), owned by the
    caller, or nullptr when the cloud is not valid
    */
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() const;
};

#endif
