#ifndef __EXTRUSION_SURFACE__
#define __EXTRUSION_SURFACE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonalSurface.h"

/**
A cross section swept along a spine, as the VRML 97 `Extrusion` (6.18).

At each spine point i the cross section, a polyline in the XZ plane, is
scaled by scale i (x and z), rotated by orientation i (an axis and an
angle), and placed in the spine-aligned cross-section plane (SCP) of the
point:
  - Y follows the spine: s(i + 1) - s(i - 1), or the first or last segment
    at the ends of an open spine. A spine is closed when its first and last
    points are the same; then both ends use s(1) - s(n - 2).
  - Z is (s(i + 1) - s(i)) x (s(i - 1) - s(i)), the end points of an open
    spine take the Z of their neighbour, a point where the spine is
    straight takes the previous Z, and a Z opposite to the previous one is
    reversed. Z is then made orthogonal to Y.
  - X is Y x Z.
  - On a straight spine, the SCP is the rotation of +Y to the direction of
    the spine applied to the XYZ axes.

Consecutive cross sections are joined by quadrilaterals, each one the two
triangles split along its diagonal from (i, k) to (i + 1, k + 1), so the
surface is exact also when they are not planar. Optional caps close the
first (`beginCap`) and last (`endCap`) cross section with a polygon, which
may be concave; a closed cross section (first point = last) leaves out its
repeated point. With `ccw` true, the front of the faces looks out of a
counterclockwise cross section (seen from +Y) and the caps look along -Y
and +Y of their SCP.

Texture coordinates follow VRML: on the side, s goes from 0 to 1 along the
cross section and t along the spine, both by length; on the caps, the
bounding square of the cross section maps to [0, 1]. `convex`, `solid` and
`creaseAngle` (radians, not applied: the faces are shaded flat) are kept.

The surface indexes of a hit are: the side triangles, 2 per quadrilateral,
cross section by cross section; then the begin cap and the end cap.

The boundary representation joins the vertices of a closed cross section
and, when its first and last cross sections are on the same places, of a
closed spine: a closed spine and cross section, or an open spine with both
caps on a closed cross section, export a solid. VRML makes the caps also
on a closed spine; when joined, both caps are on the same place looking to
opposite sides, and the boundary representation leaves the pair out (the
surface keeps them for ray queries). The surface is immutable.
*/
class ExtrusionSurface : public PolygonalSurface {
private:
    java::ArrayList<Vector2Dd> crossSection;
    java::ArrayList<Vector3Dd> spine;
    java::ArrayList<Vector2Dd> scales;
    java::ArrayList<Vector3Dd> orientationAxes;
    java::ArrayList<double> orientationAngles;
    bool beginCap;
    bool endCap;
    bool ccw;
    bool convex;
    bool solid;
    double creaseAngle;

    /**
    Points of every cross section, n x m, cross section by cross section.
    */
    static java::ArrayList<Vector3Dd> computePoints(
        const java::ArrayList<Vector2Dd>& crossSection,
        const java::ArrayList<Vector3Dd>& spine,
        const java::ArrayList<Vector2Dd>& scales,
        const java::ArrayList<Vector3Dd>& orientationAxes,
        const java::ArrayList<double>& orientationAngles);

    /** The X, Y and Z axes of the SCP at each spine point. */
    static void computeFrames(const java::ArrayList<Vector3Dd>& spine,
        java::ArrayList<Vector3Dd>& xs, java::ArrayList<Vector3Dd>& ys,
        java::ArrayList<Vector3Dd>& zs);

    static bool isClosed(const java::ArrayList<Vector3Dd>& spine);
    static bool isClosed(const java::ArrayList<Vector2Dd>& crossSection);

    /**
    Vertex index map: each point (i, k) of the grid to its vertex. With
    `welded` the repeated points of a closed cross section and of a closed
    spine (when on the same places) share a vertex.
    */
    static java::ArrayList<int> vertexMap(
        const java::ArrayList<Vector3Dd>& points, int n, int m, bool welded,
        bool closedSpine, bool closedSection);

    /**
    Side triangles and caps over the grid points, through `map`.
    */
    static java::ArrayList<java::ArrayList<int> > buildFaces(int n, int m,
        const java::ArrayList<int>& map, const java::ArrayList<int>& capMap,
        bool closedSection, bool beginCap, bool endCap, bool ccw);

    static PolygonMesh buildMesh(const java::ArrayList<Vector2Dd>& crossSection,
        const java::ArrayList<Vector3Dd>& spine,
        const java::ArrayList<Vector2Dd>& scales,
        const java::ArrayList<Vector3Dd>& orientationAxes,
        const java::ArrayList<double>& orientationAngles,
        bool beginCap, bool endCap, bool ccw, bool convex);

public:
    /**
    `scales` and `orientations` give one value for all the spine, or one
    per spine point; empty means 1 1 and no rotation. The defaults of VRML
    97 are a unit square [1 1, 1 -1, -1 -1, -1 1, 1 1] along the spine
    [0 0 0, 0 1 0], with both caps, `ccw`, `convex` and `solid` true and
    crease angle 0.
    */
    ExtrusionSurface(const java::ArrayList<Vector2Dd>& crossSection,
        const java::ArrayList<Vector3Dd>& spine,
        const java::ArrayList<Vector2Dd>& scales,
        const java::ArrayList<Vector3Dd>& orientationAxes,
        const java::ArrayList<double>& orientationAngles,
        bool beginCap, bool endCap, bool ccw, bool convex, bool solid,
        double creaseAngle);
    virtual ~ExtrusionSurface() {}

    const java::ArrayList<Vector2Dd>& getCrossSection() const;
    const java::ArrayList<Vector3Dd>& getSpine() const;
    const java::ArrayList<Vector2Dd>& getScales() const;
    const java::ArrayList<Vector3Dd>& getOrientationAxes() const;
    const java::ArrayList<double>& getOrientationAngles() const;
    bool hasBeginCap() const;
    bool hasEndCap() const;
    bool isCcw() const;
    bool isConvex() const;
    bool isSolid() const;
    double getCreaseAngle() const;

    Geometry* copyGeometry() const override;

    /**
    @return the boundary representation, with the repeated points joined
    (see the class), owned by the caller, or nullptr when the faces are
    degenerate or do not make an oriented 2-manifold
    */
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() const override;
};

#endif
