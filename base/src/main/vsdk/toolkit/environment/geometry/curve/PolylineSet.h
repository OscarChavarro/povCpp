#ifndef __POLYLINE_SET__
#define __POLYLINE_SET__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/curve/Curve.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickVolumes.h"
class PolyhedralBoundedSolid;

/**
A set of polylines over shared points, as the VRML 97 `IndexedLineSet`
(6.24). Each polyline is a list of point indexes; it is closed when its
last index is its first one. Colors are given per point or per polyline,
or not at all.

A line has no thickness: for ray queries each segment is the capsule of
radius `pickRadius` around it (a polyline of one point is a sphere). A ray
hits the boundary of the union of the capsules, with the normal of the
capsule it hits; the surface index of a hit is the index of its segment,
counting the segments of the polylines in order. The bounds include the
capsules.

The boundary representation is a wire: each polyline is a shell of its own,
its points joined by edges (`mvfs` and `smev`); a closed polyline also
closes its loop (`smef`). The set is immutable.
*/
class PolylineSet : public Curve, private _RayPickVolumes {
private:
    java::ArrayList<Vector3Dd> points;
    java::ArrayList<java::ArrayList<int> > polylines;
    java::ArrayList<ColorRgb> colors;
    bool colorPerVertex;
    double pickRadius;
    bool valid;
    java::ArrayList<int> segmentStarts;
    java::ArrayList<int> segmentEnds;
    Vector3Dd minimum;
    Vector3Dd maximum;

    static bool isValid(const java::ArrayList<Vector3Dd>& points,
        const java::ArrayList<java::ArrayList<int> >& polylines,
        const java::ArrayList<ColorRgb>& colors, bool colorPerVertex,
        double pickRadius);

    virtual int getPickVolumeCount() const override;
    virtual bool pickInterval(int index, const Ray& ray, double* start, double* end) const override;
    virtual Vector3Dd pickNormal(int index, const Vector3Dd& p) const override;
    virtual bool isPickable() const override;

public:
    /**
    @param colors one per point when `colorPerVertex`, else one per
    polyline; empty for none
    @param pickRadius thickness of the lines for ray queries, positive
    */
    PolylineSet(const java::ArrayList<Vector3Dd>& points,
        const java::ArrayList<java::ArrayList<int> >& polylines,
        const java::ArrayList<ColorRgb>& colors, bool colorPerVertex,
        double pickRadius);
    virtual ~PolylineSet() override {}

    const java::ArrayList<Vector3Dd>& getPoints() const;
    const java::ArrayList<java::ArrayList<int> >& getPolylines() const;
    const java::ArrayList<ColorRgb>& getColors() const;
    bool isColorPerVertex() const;
    double getPickRadius() const;
    int getSegmentCount() const;

    /**
    @return false when an index is out of range, a polyline is empty, the
    colors do not match or the pick radius is not positive; then the set
    has no segments and its bounds are indeterminate
    */
    bool isValid() const;

    using Curve::doIntersectionFirstHit;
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
    virtual Calligraphic3DBuffer* exportToCalligraphic3DBuffer() override;

    /**
    @return the wire boundary representation (see the class), owned by the
    caller, or nullptr when the set is not valid
    */
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() const;
};

#endif
