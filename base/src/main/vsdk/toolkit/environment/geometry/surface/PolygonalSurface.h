#ifndef __POLYGONAL_SURFACE__
#define __POLYGONAL_SURFACE__

#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
class PolyhedralBoundedSolid;
class Ray;
class RayHit;

/**
A surface given by parameters of its own (an elevation grid, an extrusion)
whose shape is a fixed mesh of planar polygons, generated once from them.
Ray queries and bounds are those of that mesh, reported as hits of this
surface; the surface index of a hit is the index of the polygon.

Subclasses generate the mesh and may refine the detail of a hit (i.e. a
normal per quadrilateral of the source).
*/
class PolygonalSurface : public Surface {
private:
    PolygonMesh mesh;

protected:
    explicit PolygonalSurface(const PolygonMesh& mesh);

    const PolygonMesh& getMesh() const;

    /**
    Changes the detail of a hit on polygon `face` after the mesh filled it.
    The default changes nothing.
    */
    virtual void refineDetail(int face, bool normalReversed, RayHit* hit) const;

public:
    virtual ~PolygonalSurface() {}

    int getPolygonCount() const;

    bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const override;
    void doExtraInformation(const Ray& inRay, double inT, RayHit* outHit) const override;
    RayCrossingSupport emitRayCrossings(const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const override;
    RayFirstHitStatus queryFirstHit(const Ray& ray,
        const RayCrossingQuery& query, RayHit* result,
        RayBoundary* boundary = nullptr) const override;
    RayFirstHitStatus querySurfaceDetail(const Ray& ray,
        const RayBoundary& boundary, RayHit* hit) const override;
    void getBounds(GeometryBounds& result) const override;
    double* getMinMax() const override;

    /**
    @return the boundary representation of the mesh (see
    `PolygonMesh::exportToPolyhedralBoundedSolid`), owned by the caller, or
    nullptr
    */
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() const;
};

#endif
