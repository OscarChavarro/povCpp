//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [HORM2006] Hormann Kai, Floater Michael S. "Mean value coordinates for  =
//=     arbitrary planar polygons", ACM Transactions on Graphics 25(4),     =
//=     2006.                                                               =

#ifndef __POLYGON_MESH__
#define __POLYGON_MESH__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
class PolyhedralBoundedSolid;
class Ray;
class RayHit;

/**
A mesh of planar polygons with any number of sides, convex or not, as the
VRML 97 `IndexedFaceSet` gives them when its faces are not all triangles or
all quadrilaterals. The polygons are kept as they are: they are never split
into triangles.

Each face is a list of vertex indexes, counterclockwise seen from its front.
Optionally each vertex has a normal, a color and texture coordinates (an
empty list means none). The mesh also keeps three hints of its source:
  - `convex`: every face is convex (queries do not depend on it);
  - `solid`: only the front of the faces is meant to be seen (rays hit both
    sides anyway);
  - `creaseAngle`, in radians: where shading normals are smoothed when there
    are no vertex normals. Not applied yet: without vertex normals the faces
    are shaded flat.

A mesh is valid when every face has at least 3 vertices, every index refers
to a vertex, and every attribute list is empty or has one element per
vertex. An invalid mesh is not hit by rays and has indeterminate bounds.

It is a surface: it bounds no volume by itself, and takes part in CSG only
through its boundary representation (see `exportToPolyhedralBoundedSolid`).
The mesh is immutable.
*/
class PolygonMesh : public Surface {
private:
    java::ArrayList<Vector3Dd> positions;
    java::ArrayList<java::ArrayList<int> > faces;
    java::ArrayList<Vector3Dd> normals;
    java::ArrayList<ColorRgb> colors;
    java::ArrayList<Vector2Dd> uvs;
    bool convex;
    bool solid;
    double creaseAngle;

    bool valid;
    /// Unit normal of each face (Newell's), zero for a degenerate face
    java::ArrayList<Vector3Dd> faceNormals;
    Vector3Dd minimum;
    Vector3Dd maximum;

    void computeDerivedData();

    /**
    Parameter of the hit of the ray with face `face`, edges and vertices
    included, if it is in [minT, maxT].
    */
    bool faceHit(int face, const Ray& ray, double minT, double maxT,
        double& t) const;

    /**
    @return true when `p`, on the plane of face `face`, is inside the face
    or on its border (crossing number test in the projection on the
    coordinate plane most parallel to the face)
    */
    bool containsPoint(int face, const Vector3Dd& p) const;

    /**
    Mean value coordinates of `p` on face `face` ([HORM2006]): one weight
    per vertex of the face, summing 1, also for concave faces.
    */
    void meanValueWeights(int face, const Vector3Dd& p,
        java::ArrayList<double>& weights) const;

    /**
    Point, normal (interpolated from the vertex normals when there are any)
    and texture coordinates of the hit at `t` on face `face`.
    */
    void fillDetail(const Ray& ray, double t, int face, bool normalReversed,
        RayHit* hit) const;

    /**
    @return the status of a query that cannot be answered, or `Hit` when it
    can
    */
    RayFirstHitStatus validateQuery(const Ray& ray,
        const RayCrossingQuery& query) const;

    /**
    The mesh as a closed polygon mesh: itself when every edge has a face on
    each side, else two sheets of opposite orientation joined at its border
    (see `exportToPolyhedralBoundedSolid`).
    @return false when the mesh is not an oriented 2-manifold
    */
    bool closedPolygonMesh(java::ArrayList<Vector3Dd>& outPositions,
        java::ArrayList<java::ArrayList<int> >& outFaces) const;

public:
    /**
    A mesh without vertex attributes, convex and solid false, crease angle 0
    (the defaults of VRML 97 are convex and solid true).
    */
    PolygonMesh(const java::ArrayList<Vector3Dd>& positions,
        const java::ArrayList<java::ArrayList<int> >& faces);
    PolygonMesh(const java::ArrayList<Vector3Dd>& positions,
        const java::ArrayList<java::ArrayList<int> >& faces,
        const java::ArrayList<Vector3Dd>& normals,
        const java::ArrayList<ColorRgb>& colors,
        const java::ArrayList<Vector2Dd>& uvs,
        bool convex, bool solid, double creaseAngle);
    virtual ~PolygonMesh() {}

    int getVertexCount() const;
    int getFaceCount() const;
    Vector3Dd getPosition(int vertex) const;
    const java::ArrayList<int>& getFace(int face) const;
    bool hasNormals() const;
    bool hasColors() const;
    bool hasUvs() const;
    Vector3Dd getNormal(int vertex) const;
    ColorRgb getColor(int vertex) const;
    Vector2Dd getUv(int vertex) const;
    bool isConvex() const;
    bool isSolid() const;
    double getCreaseAngle() const;
    bool isValid() const;

    Geometry* copyGeometry() const override;

    bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const override;
    void doExtraInformation(const Ray& inRay, double inT, RayHit* outHit) const override;

    /**
    Every hit with a face, in order of the parameter, `Unclassified` (the
    mesh has no interior), with the index of the face as surface index.
    */
    RayCrossingSupport emitRayCrossings(const Ray& ray,
        const RayCrossingQuery& query, RayCrossingSink& sink) const override;
    RayFirstHitStatus queryFirstHit(const Ray& ray,
        const RayCrossingQuery& query, RayHit* result,
        RayBoundary* boundary = nullptr) const override;
    RayFirstHitStatus querySurfaceDetail(const Ray& ray,
        const RayBoundary& boundary, RayHit* hit) const override;

    /** Bounds of the vertices used by the faces. */
    void getBounds(GeometryBounds& result) const override;
    double* getMinMax() const override;

    /**
    Boundary representation of the mesh, built by
    `PolyhedralBoundedSolidMeshConstructions` with the same polygons:
      - When every edge has a face on each side (a closed mesh) it is the
        solid it bounds, one shell per connected part.
      - Otherwise it is a lamina ([MANT1988] 12.2): the faces as they are
        (the front sheet) plus their copies reversed (the back sheet), on
        the same places. Both sheets share the vertices on the border of the
        mesh, where they are joined, and the back sheet has its own copy of
        the other vertices. An edge between two border vertices that is not
        on the border (a chord) cannot be in both sheets: on the back sheet
        it is split at its middle by a new vertex.
    The faces must be planar.
    @return a new solid, owned by the caller, or nullptr when the mesh is
    not valid, has no faces or is not an oriented 2-manifold (with or
    without border)
    */
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() const;
};

#endif
