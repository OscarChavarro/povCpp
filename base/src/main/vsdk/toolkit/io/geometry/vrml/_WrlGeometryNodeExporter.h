#ifndef __WRL_GEOMETRY_NODE_EXPORTER__
#define __WRL_GEOMETRY_NODE_EXPORTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNode.h"

class Geometry;
class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _PolyhedralBoundedSolidVertex;

/**
VITRAL geometry as VRML geometry nodes (clause 6), the inverse of
`_WrlGeometryNodeImporter`:

- `Sphere`, `Box`, `Cone` with equal radii (`Cylinder`) or with a zero
  top radius (`Cone`), each with the map between the conventions of the
  two primitives;
- `TriangleMesh`, `QuadMesh` and `PolygonMesh` as `IndexedFaceSet`;
- `ElevationGridSurface`, `ExtrusionSurface`, `PolylineSet` and
  `PointCloud` as `ElevationGrid`, `Extrusion`, `IndexedLineSet` and
  `PointSet`;
- any other geometry as an `IndexedFaceSet` of the polygons of its
  boundary representation, or of its triangles.

Private to the package: `WrlSceneExporter` uses it. The nodes go to the
list of the document being built.
*/
class _WrlGeometryNodeExporter {
  private:
    bool omittingDefaults;
    java::ArrayList<WrlNode *> *nodes;

    static java::ArrayList<double> numbersOf(const java::ArrayList<Vector3Dd> &vectors);
    static java::ArrayList<double> numbersOf(const java::ArrayList<Vector2Dd> &vectors);
    static java::ArrayList<double> numbersOf(const java::ArrayList<ColorRgb> &colors);
    static java::ArrayList<double> indexesOf(const java::ArrayList<java::ArrayList<int> > &lists);
    static java::ArrayList<Vector3Dd> mapped(const java::ArrayList<Vector3Dd> &points, const Matrix4x4d &map);

    static bool polygonsOf(Geometry *geometry, java::ArrayList<Vector3Dd> *points,
        java::ArrayList<java::ArrayList<int> > *faces, bool *closed);
    static void addBrepPolygons(PolyhedralBoundedSolid *solid, java::ArrayList<Vector3Dd> *points,
        java::ArrayList<java::ArrayList<int> > *faces);
    static void addTriangulatedFace(_PolyhedralBoundedSolidFace *face, java::ArrayList<Vector3Dd> *points,
        java::ArrayList<java::ArrayList<int> > *faces,
        java::HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexes);
    static int indexOf(const _PolyhedralBoundedSolidVertex *vertex, java::ArrayList<Vector3Dd> *points,
        java::HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexes);

    /// A Coordinate, Normal, Color or TextureCoordinate node; nullptr for no values
    const WrlNode *valuesNode(const char *type, const char *field, const java::ArrayList<double> &values);
    const WrlNode *faceSetNode(
        const java::ArrayList<double> &points,
        const java::ArrayList<java::ArrayList<int> > &faces,
        const java::ArrayList<double> &normals,
        const java::ArrayList<double> &colors,
        const java::ArrayList<double> &uvs,
        bool convex,
        bool solid,
        double creaseAngle);
    const WrlNode *lineSetNode(
        const java::ArrayList<Vector3Dd> &points,
        const java::ArrayList<java::ArrayList<int> > &polylines,
        const java::ArrayList<ColorRgb> &colors,
        bool colorPerVertex);
    const WrlNode *pointSetNode(const java::ArrayList<Vector3Dd> &points, const java::ArrayList<ColorRgb> &colors);
    const WrlNode *polygonsNode(Geometry *geometry, const Matrix4x4d &map);
    const WrlNode *meshNode(Geometry *geometry);
    const WrlNode *elevationGridNode(Geometry *geometry);
    const WrlNode *extrusionNode(Geometry *geometry);

  public:
    _WrlGeometryNodeExporter(bool omittingDefaults, java::ArrayList<WrlNode *> *nodes);
    _WrlGeometryNodeExporter(const _WrlGeometryNodeExporter &) = delete;
    _WrlGeometryNodeExporter &operator=(const _WrlGeometryNodeExporter &) = delete;

    /**
    The node of a geometry.
    @param local takes the VITRAL geometry to the VRML node: the shape is
    placed by the body placement times its inverse
    @param losses what the node cannot keep
    @return nullptr when the geometry has no node and no polygons
    */
    const WrlNode *exportGeometry(Geometry *geometry, Matrix4x4d *local, java::ArrayList<java::String> *losses);

    /**
    The geometry already placed, for a placement that a Transform cannot
    give (one with a reflection): lines and points keep their node, any
    other geometry is written as its polygons, without normals, colors
    or texture coordinates.
    @return nullptr when the geometry has no polygons
    */
    const WrlNode *exportPlaced(Geometry *geometry, const Matrix4x4d &placement);
};

#endif
