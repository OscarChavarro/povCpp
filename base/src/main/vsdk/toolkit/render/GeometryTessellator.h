#ifndef __GEOMETRY_TESSELLATOR__
#define __GEOMETRY_TESSELLATOR__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/TriangleArrayBuilder.h"

class Arrow;
class Box;
class Cone;
class FunctionalExplicitSurface;
class Geometry;
class HeightFieldSolid;
class ImplicitSolid;
class InfinitePlane;
class ParametricBiCubicPatch;
class Prism;
class QuadMesh;
class QuadricSurface;
class SubdividedBezierPatch;
class Torus;
class TriangleMesh;
class TriangleStripMesh;
class Tube;
class VoxelVolume;

/**
Tessellation of the geometries drawn as triangle meshes, shared by every
adapter that caches GPU meshes (the mesh based renderers of `opengl1` and
`opengl4`):

- `meshKey` gives a string that identifies the mesh of a geometry (equal
  keys give equal meshes), so the adapters keep one GPU mesh per key.
- `tessellate` gives the triangle arrays of the geometry (see
  `TriangleArrayBuilder`), which the adapters only upload.

Both dispatch on the class of the geometry to the methods of each kind
(`coneMeshKey`/`tessellateCone`...), and give null for the geometries that
are not tessellated here. The solids with no parametric tessellation
(quadrics, implicit solids and height fields) are tessellated by
`SolidBoundaryTessellator` within their finite bounds (the unbounded ones
clipped by the cube of `ImplicitSolid::DEFAULT_CLIPPING_HALF_SIZE`).

C++ counterpart of Java's `vsdk.toolkit.render.GeometryTessellator`. C++
port notes:
- Java's null key is an empty string, and the `tessellate*` methods return
  new arrays owned by the caller (nullptr for Java's null).
- The numbers of the keys are written as Java writes them
  (`java::Double::toString`); Java's `System.identityHashCode` is the
  address of the object (`%p`). As in the former `opengl4` renderers, the
  key of a box holds its two corners (a C++ box may be off center), the
  one of a triangle mesh also its sizes, the one of a functional explicit
  surface its bounds, tessellation hints and expression, and the one of a
  parametric patch a weighted sum of its geometry matrices.
- `TriangleMesh` has no double sided flag in C++: `tessellate` and
  `tessellateSolidBoundary` give single sided meshes.
*/
class GeometryTessellator {
public:
    /// Divisions around the axis of cones, tubes and arrows
    static constexpr int SLICES = 32;
    /// Divisions along the major circle of a torus
    static constexpr int TORUS_MAJOR_SEGMENTS = 48;
    /// Divisions along the minor circle of a torus
    static constexpr int TORUS_MINOR_SEGMENTS = 24;
    /// Steps along each parameter of a subdivided Bezier patch
    static constexpr int BEZIER_TESSELLATION_STEPS = 24;
    /// Cells along the longest side of the bounds of a tessellated solid
    static constexpr int SOLID_BOUNDARY_RESOLUTION = 64;
    /// Side of the square shown for an infinite plane
    static constexpr double INFINITE_PLANE_SIZE = 20.0;
    /// Tiles along each side of the square shown for an infinite plane
    static constexpr int INFINITE_PLANE_TILES = 10;

    //= Dispatch =========================================================

    /**
    @param geometry a geometry
    @return a string that identifies its mesh, or an empty one if it is not
    tessellated here
    */
    static java::String meshKey(Geometry* geometry);

    /**
    @param geometry a geometry
    @param withTangentFrames true to build the tangents and binormals
    @return its triangle arrays (owned by the caller), or null if it is not
    tessellated here or it can not be tessellated
    */
    static TriangleArrayBuilder::TriangleArrays* tessellate(
        Geometry* geometry, bool withTangentFrames);

    //= Volumes ==========================================================

    static java::String coneMeshKey(const Cone* cone);

    /**
    @return the side and the caps of the cone (the top one if its radius is
    not zero), `SLICES` divisions around its axis
    */
    static TriangleArrayBuilder::TriangleArrays* tessellateCone(
        const Cone* cone, bool withTangentFrames);

    static java::String arrowMeshKey(const Arrow* arrow);

    /**
    @param slices divisions around the axis (`SLICES` for the meshes of
    `tessellate`, fewer for the arrows of the gizmos)
    @return the base cylinder (side and bottom cap) and the head cone (side
    and the ring under it) of the arrow
    */
    static TriangleArrayBuilder::TriangleArrays* tessellateArrow(
        const Arrow* arrow, int slices, bool withTangentFrames);

    static java::String boxMeshKey(const Box* box);

    /**
    @return the six faces of the box
    */
    static TriangleArrayBuilder::TriangleArrays* tessellateBox(
        const Box* box, bool withTangentFrames);

    static java::String torusMeshKey(const Torus* torus);

    /**
    @param majorSegments divisions along the major circle
    (`TORUS_MAJOR_SEGMENTS` for the meshes of `tessellate`)
    @param minorSegments divisions along the minor circle
    (`TORUS_MINOR_SEGMENTS` for the meshes of `tessellate`)
    @return the surface of the torus, majorSegments x minorSegments quads
    */
    static TriangleArrayBuilder::TriangleArrays* tessellateTorus(
        const Torus* torus, int majorSegments, int minorSegments,
        bool withTangentFrames);

    /**
    @param bigR major radius
    @param smallR minor radius
    @param w angle along the major circle
    @param v angle along the minor circle
    @return the point of the torus at those angles
    */
    static Vector3Dd torusPoint(double bigR, double smallR, double w,
                                double v);

    /**
    @return the unit normal of the torus at the angles w and v
    */
    static Vector3Dd torusNormal(double w, double v);

    static java::String tubeMeshKey(const Tube* tube);

    /**
    @return the walls and caps of the tube (a ring visible from both sides,
    if it is a washer)
    */
    static TriangleArrayBuilder::TriangleArrays* tessellateTube(
        const Tube* tube, bool withTangentFrames);

    static java::String prismMeshKey(const Prism* prism);

    /**
    @return the walls and the caps of the prism, or null if it has no valid
    parameters
    */
    static TriangleArrayBuilder::TriangleArrays* tessellatePrism(
        const Prism* prism, bool withTangentFrames);

    static java::String voxelVolumeMeshKey(const VoxelVolume* volume);

    /**
    @return the boundary faces of the filled voxels (the volume fills the
    cube from -1 to 1), or null if no voxel is filled
    */
    static TriangleArrayBuilder::TriangleArrays* tessellateVoxelVolume(
        const VoxelVolume* volume, bool withTangentFrames);

    static java::String quadricSurfaceMeshKey(const QuadricSurface* quadric);

    static java::String implicitSolidMeshKey(ImplicitSolid* solid);

    static java::String heightFieldSolidMeshKey(const HeightFieldSolid* solid);

    /**
    @param geometry solid with no parametric tessellation
    @return the boundary of the solid, built by `SolidBoundaryTessellator`
    with `SOLID_BOUNDARY_RESOLUTION` cells along the longest side of its
    bounds, or null if its bounds can not be determined or it is empty
    */
    static TriangleArrayBuilder::TriangleArrays* tessellateSolidBoundary(
        Geometry* geometry, bool withTangentFrames);

    //= Surfaces =========================================================

    static java::String triangleMeshMeshKey(TriangleMesh* mesh);

    /**
    @param doubleSided true to make it visible from both sides
    @return a copy of the triangles of the mesh (normal +z where it has no
    normals, texture coordinates 0 where it has none), or null if it has no
    vertices or triangles
    */
    static TriangleArrayBuilder::TriangleArrays* tessellateTriangleMesh(
        TriangleMesh* mesh, bool doubleSided, bool withTangentFrames);

    static java::String quadMeshMeshKey(const QuadMesh* mesh);

    /**
    @return the quads of the mesh, visible from both sides (the normal of a
    quad, the cross product of its diagonals, where it has no normals), or
    null if it has no vertices or quads; quads with indexes out of range are
    skipped
    */
    static TriangleArrayBuilder::TriangleArrays* tessellateQuadMesh(
        QuadMesh* mesh, bool withTangentFrames);

    static java::String triangleStripMeshMeshKey(
        const TriangleStripMesh* strips);

    /**
    @return the triangles of the strips, visible from both sides (the
    normal of a triangle where a vertex has no normal; degenerate triangles
    skipped), or null if it has no triangles
    */
    static TriangleArrayBuilder::TriangleArrays* tessellateTriangleStripMesh(
        TriangleStripMesh* strips, bool withTangentFrames);

    static java::String functionalExplicitSurfaceMeshKey(
        const FunctionalExplicitSurface* surface);

    /**
    @return the triangles of the internal mesh of the surface, visible from
    both sides, with texture coordinates from its x and y bounds, or null if
    it has no valid tessellation (i.e. its function could not be evaluated)
    */
    static TriangleArrayBuilder::TriangleArrays*
    tessellateFunctionalExplicitSurface(
        const FunctionalExplicitSurface* surface, bool withTangentFrames);

    static java::String parametricBiCubicPatchMeshKey(
        const ParametricBiCubicPatch* patch);

    /**
    @return the grid of `getApproximationSteps()` x `getApproximationSteps()`
    cells of the patch, visible from both sides
    */
    static TriangleArrayBuilder::TriangleArrays*
    tessellateParametricBiCubicPatch(ParametricBiCubicPatch* patch,
                                     bool withTangentFrames);

    static java::String subdividedBezierPatchMeshKey(
        const SubdividedBezierPatch* patch);

    /**
    @return the patch tessellated by `BezierPatchTessellator` in
    `BEZIER_TESSELLATION_STEPS` x `BEZIER_TESSELLATION_STEPS` steps, visible
    from both sides, or null if it can not be tessellated
    */
    static TriangleArrayBuilder::TriangleArrays*
    tessellateSubdividedBezierPatch(const SubdividedBezierPatch* patch,
                                    bool withTangentFrames);

    static java::String infinitePlaneMeshKey(const InfinitePlane* plane);

    /**
    @param outFrame receives the point of the plane closest to the origin,
    two orthonormal directions (u, v) on it and its normal n, with (u, v, n)
    right handed
    */
    static void calculateInfinitePlaneFrame(const InfinitePlane* plane,
                                            Vector3Dd outFrame[4]);

    /**
    @param outMinMax receives the bounding box (as given by
    `Geometry::getMinMax()`) of the square of side `INFINITE_PLANE_SIZE`
    shown for the plane, centered at its point closest to the origin
    */
    static void calculateInfinitePlaneShownMinMax(const InfinitePlane* plane,
                                                  double outMinMax[6]);

    /**
    @return the square shown for the plane, `INFINITE_PLANE_TILES` x
    `INFINITE_PLANE_TILES` quads, visible from both sides
    */
    static TriangleArrayBuilder::TriangleArrays* tessellateInfinitePlane(
        const InfinitePlane* plane, bool withTangentFrames);

private:
    GeometryTessellator();

    static java::String keyOf(const Vector3Dd& v);
    static java::String keyOf(double value);
    static java::String identityOf(const void* object);
    static TriangleArrayBuilder::TriangleArrays* newArrays(
        const TriangleArrayBuilder& builder);
    static void addBoxFace(TriangleArrayBuilder& builder, const Vector3Dd& n,
                           const Vector3Dd& a, const Vector3Dd& b,
                           const Vector3Dd& c, const Vector3Dd& d);
    static void addTubeInternalWall(TriangleArrayBuilder& builder, double r,
                                    double h);
    static void addVoxelFace(TriangleArrayBuilder& builder, const int cell[3],
                             const double step[3], int axis, bool positive);
    static void addPatchCell(TriangleArrayBuilder& builder,
                             const java::ArrayList<Vector3Dd>& points,
                             const java::ArrayList<Vector3Dd>& normals,
                             int i, int j, int steps);
    static Vector3Dd validNormal(const Vector3Dd& normal,
                                 const Vector3Dd& fallback);
};

#endif
