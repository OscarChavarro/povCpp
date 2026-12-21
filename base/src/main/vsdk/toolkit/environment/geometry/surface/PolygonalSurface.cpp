#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossing.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSink.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonalSurface.h"

namespace {

/// Passes the crossings of the mesh on as crossings of the surface
class OwnerSink : public RayCrossingSink {
public:
    OwnerSink(const Geometry* owner, RayCrossingSink& target) : owner(owner), target(target) {}
    void crossing(const RayCrossing& event) override
    {
        RayCrossing relabeled(event);
        relabeled.geometry = owner;
        target.crossing(relabeled);
    }

private:
    const Geometry* owner;
    RayCrossingSink& target;
};

}

PolygonalSurface::PolygonalSurface(const PolygonMesh& mesh) : mesh(mesh)
{
}

const PolygonMesh& PolygonalSurface::getMesh() const { return mesh; }
int PolygonalSurface::getPolygonCount() const { return mesh.getFaceCount(); }

void
PolygonalSurface::refineDetail(int, bool, RayHit*) const
{
}

bool
PolygonalSurface::doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const
{
    RayHit local;
    return queryFirstHit(inRay,
        RayCrossingQuery(VSDK::EPSILON, java::Double::POSITIVE_INFINITY),
        outHit != nullptr ? outHit : &local) == RayFirstHitStatus::Hit;
}

void
PolygonalSurface::doExtraInformation(const Ray& inRay, double inT, RayHit* outHit) const
{
    if ( outHit != nullptr ) {
        queryFirstHit(inRay, RayCrossingQuery(inT, inT), outHit);
    }
}

RayCrossingSupport
PolygonalSurface::emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
    RayCrossingSink& sink) const
{
    OwnerSink owned(this, sink);
    return mesh.emitRayCrossings(ray, query, owned);
}

RayFirstHitStatus
PolygonalSurface::queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
    RayHit* result, RayBoundary* boundary) const
{
    RayBoundary inner;
    RayFirstHitStatus status = mesh.queryFirstHit(ray, query, result, &inner);
    if ( boundary != nullptr ) {
        *boundary = RayBoundary();
    }
    if ( status != RayFirstHitStatus::Hit ) {
        return status;
    }
    if ( boundary != nullptr ) {
        *boundary = RayBoundary(inner.t, this, false, inner.surfaceIndex);
    }
    if ( result != nullptr && result->needsAnySurfaceData() ) {
        refineDetail((int)inner.surfaceIndex, false, result);
    }
    return status;
}

RayFirstHitStatus
PolygonalSurface::querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
    RayHit* hit) const
{
    if ( boundary.geometry != this ) {
        if ( hit != nullptr ) {
            hit->clear();
        }
        return RayFirstHitStatus::InvalidInput;
    }
    RayBoundary inner(boundary);
    inner.geometry = &mesh;
    RayFirstHitStatus status = mesh.querySurfaceDetail(ray, inner, hit);
    if ( status == RayFirstHitStatus::Hit ) {
        refineDetail((int)boundary.surfaceIndex, boundary.normalReversed, hit);
    }
    return status;
}

void
PolygonalSurface::getBounds(GeometryBounds& result) const
{
    mesh.getBounds(result);
}

double*
PolygonalSurface::getMinMax() const
{
    return mesh.getMinMax();
}

PolyhedralBoundedSolid*
PolygonalSurface::exportToPolyhedralBoundedSolid() const
{
    return mesh.exportToPolyhedralBoundedSolid();
}
