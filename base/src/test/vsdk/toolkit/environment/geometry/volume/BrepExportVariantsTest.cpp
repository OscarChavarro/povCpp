#include <cmath>
#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
Variants of the boundary representations exported by the primitives: a
sphere made of quadrilaterals (triangles only at the poles) and the open
lamina of the lateral surface of a cylinder, a frustum and a cone (besides
the default closed solid), and a washer (or a disk) split into
quadrilaterals (or triangles) instead of two faces with a hole.
*/
namespace {

int loopSize(_PolyhedralBoundedSolidLoop* loop)
{
    _PolyhedralBoundedSolidHalfEdge* start = loop->boundaryStartHalfEdge;
    _PolyhedralBoundedSolidHalfEdge* he = start;
    int count = 0;
    do {
        count++;
        he = he->next();
    } while ( he != start );
    return count;
}

Vector3Dd faceCentroid(_PolyhedralBoundedSolidFace* face)
{
    _PolyhedralBoundedSolidHalfEdge* start =
        face->boundariesList.get(0)->boundaryStartHalfEdge;
    _PolyhedralBoundedSolidHalfEdge* he = start;
    Vector3Dd sum(0, 0, 0);
    int count = 0;
    do {
        sum = sum.add(he->startingVertex->position);
        count++;
        he = he->next();
    } while ( he != start );
    return sum.multiply(1.0 / count);
}

void expectTopology(PolyhedralBoundedSolid* solid, int vertices, int edges,
    int faces)
{
    PolyhedralBoundedSolidTopologySummary topology =
        PolyhedralBoundedSolidTopologySummary::from(solid);
    EXPECT_EQ(topology.getVertexCount(), vertices);
    EXPECT_EQ(topology.getEdgeCount(), edges);
    EXPECT_EQ(topology.getFaceCount(), faces);
    EXPECT_EQ(topology.getShellCount(), 1);
}

/**
Checks that the faces with ids in [1, 1] U [3, n+1] point away from the
axis and the other ones towards it, that every face is planar and has the
expected number of vertices.
*/
void expectOpenLaminaSides(PolyhedralBoundedSolid* solid, int n,
    int verticesPerFace)
{
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        EXPECT_EQ(face->boundariesList.size(), 1);
        EXPECT_EQ(loopSize(face->boundariesList.get(0)), verticesPerFace);
        EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator::
            validateFaceIsPlanar(face));
        Vector3Dd normal = face->containingPlaneNormal();
        Vector3Dd centroid = faceCentroid(face);
        double radial = normal.x() * centroid.x() + normal.y() * centroid.y();
        bool outer = face->id == 1 || (face->id >= 3 && face->id <= n + 1);
        EXPECT_EQ(radial > 0, outer) << "face " << face->id;
    }
}

}

TEST(BrepExportVariantsTest, given_sphere_when_exported_then_onlyTheFacesAtThePolesAreTriangles)
{
    // 1. Arrange
    Sphere sphere(2.0);

    // Action
    PolyhedralBoundedSolid* solid = sphere.exportToPolyhedralBoundedSolid(8, 4);

    // Assert
    // 2 poles + 3 parallels of 8 vertices; 2 fans of 8 triangles and 2 bands
    // of 8 quadrilaterals
    expectTopology(solid, 26, 56, 32);

    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        // 1. Arrange
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        double topZ = std::fabs(faceCentroid(face).z());

        // Action
        int size = loopSize(face->boundariesList.get(0));

        // Assert
        // The centroids of the fans are the farthest from the equator
        EXPECT_EQ(size, topZ > 1.5 ? 3 : 4);
    }
    delete solid;
}

TEST(BrepExportVariantsTest, given_sphere_when_exported_then_bandsArePlanarQuads)
{
    // 1. Arrange
    int meridians = 16;
    int parallels = 8;
    Sphere sphere(2.0);
    int vertices = 2 + (parallels - 1) * meridians;
    int faces = 2 * meridians + (parallels - 2) * meridians;
    int triangles = 0;
    int quadrilaterals = 0;
    java::String msg;

    // Action
    PolyhedralBoundedSolid* solid = sphere.exportToPolyhedralBoundedSolid(
        meridians, parallels);

    // Assert
    expectTopology(solid, vertices, vertices + faces - 2, faces);

    // Action / Assert
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        int size = loopSize(face->boundariesList.get(0));
        if ( size == 3 ) {
            triangles++;
        }
        else if ( size == 4 ) {
            quadrilaterals++;
        }
        EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator::
            validateFaceIsPlanar(face));
        // Outward normals
        EXPECT_GT(face->containingPlaneNormal().dotProduct(
            faceCentroid(face)), 0.0);
    }

    // Assert
    EXPECT_EQ(triangles, 2 * meridians);
    EXPECT_EQ(quadrilaterals, (parallels - 2) * meridians);

    // Action
    const bool strictlyValid = PolyhedralBoundedSolidValidationEngine::validateStrict(solid,
        &msg);

    // Assert
    EXPECT_TRUE(strictlyValid) << msg.c_str();
    delete solid;
}

TEST(BrepExportVariantsTest, given_cylinder_when_exportedByDefault_then_isClosedSolid)
{
    // 1. Arrange
    int n = 12;
    Cone cylinder(1.5, 1.5, 3.0);

    // Action
    PolyhedralBoundedSolid* solid = cylinder.exportToPolyhedralBoundedSolid(n, 1);

    // Assert
    expectTopology(solid, 2 * n, 3 * n, n + 2);
    delete solid;
}

TEST(BrepExportVariantsTest, given_cylinder_when_exportedWithoutCaps_then_isOpenLaminaOfQuads)
{
    // 1. Arrange
    int n = 12;
    Cone cylinder(1.5, 1.5, 3.0);

    // Action
    PolyhedralBoundedSolid* solid = cylinder.exportToPolyhedralBoundedSolid(n,
        1, false);

    // Assert
    // Two coincident sides of n quadrilaterals; each vertical edge appears
    // twice (once per side): V - E + F = 0, genus 1
    expectTopology(solid, 2 * n, 4 * n, 2 * n);
    expectOpenLaminaSides(solid, n, 4);
    for ( long i = 0; i < solid->getVerticesList().size(); i++ ) {
        Vector3Dd p = solid->getVerticesList().get(i)->position;
        EXPECT_NEAR(std::hypot(p.x(), p.y()), 1.5, 1e-9);
        EXPECT_TRUE(p.z() == 0.0 || p.z() == 3.0);
    }

    // Action
    const bool intermediatelyValid = PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        solid, false);

    // Assert
    EXPECT_TRUE(intermediatelyValid);
    delete solid;
}

TEST(BrepExportVariantsTest, given_frustum_when_exportedWithoutCaps_then_isOpenLaminaOfPlanarQuads)
{
    // 1. Arrange
    int n = 10;
    Cone frustum(2.0, 0.5, 1.0);

    // Action
    PolyhedralBoundedSolid* solid = frustum.exportToPolyhedralBoundedSolid(n,
        3, false);

    // Assert
    expectTopology(solid, 2 * n, 4 * n, 2 * n);
    expectOpenLaminaSides(solid, n, 4);
    for ( long i = 0; i < solid->getVerticesList().size(); i++ ) {
        Vector3Dd p = solid->getVerticesList().get(i)->position;
        double expectedRadius = p.z() == 0.0 ? 2.0 : 0.5;
        EXPECT_NEAR(std::hypot(p.x(), p.y()), expectedRadius, 1e-9);
    }
    delete solid;
}

TEST(BrepExportVariantsTest, given_cone_when_exportedWithoutCaps_then_isOpenLaminaOfTriangleFans)
{
    // 1. Arrange
    int n = 8;
    Cone cone(1.0, 0.0, 2.0);

    // Action
    PolyhedralBoundedSolid* solid = cone.exportToPolyhedralBoundedSolid(n, 1,
        false);

    // Assert
    // Base ring plus one apex per side; n edges on the ring and n to each
    // apex: V - E + F = 2, a lamina with the topology of a sphere
    expectTopology(solid, n + 2, 3 * n, 2 * n);
    expectOpenLaminaSides(solid, n, 3);

    // Action
    const bool intermediatelyValid = PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        solid, false);

    // Assert
    EXPECT_TRUE(intermediatelyValid);
    delete solid;
}

/**
Checks that the faces with ids in [1, 1] U [3, n+1] face +Z and the other
ones -Z, that every face is planar, lies on the plane z = h and has the
expected number of vertices.
*/
static void expectFlatLaminaSides(PolyhedralBoundedSolid* solid, int n,
    int verticesPerFace, double h)
{
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        EXPECT_EQ(face->boundariesList.size(), 1);
        EXPECT_EQ(loopSize(face->boundariesList.get(0)), verticesPerFace);
        EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator::
            validateFaceIsPlanar(face));
        EXPECT_NEAR(faceCentroid(face).z(), h, 1e-12);
        bool up = face->id == 1 || (face->id >= 3 && face->id <= n + 1);
        EXPECT_NEAR(face->containingPlaneNormal().z(), up ? 1.0 : -1.0,
            1e-9) << "face " << face->id;
    }
}

TEST(BrepExportVariantsTest, given_washer_when_builtWithQuadrilaterals_then_isLaminaOfRadialQuadrilaterals)
{
    // 1. Arrange
    int n = 12;

    // Action
    PolyhedralBoundedSolid* solid = Tube::createWasherLamina(0.5, 2.0, 0.25,
        n, true);

    // Assert
    // Same vertices as the washer, n radial edges per side: V - E + F = 0
    expectTopology(solid, 2 * n, 4 * n, 2 * n);
    expectFlatLaminaSides(solid, n, 4, 0.25);

    // Action / Assert
    for ( int k = 0; k < n; k++ ) {
        Vector3Dd external = solid->findVertex(k + 1)->position;
        Vector3Dd internal =
            solid->findVertex(n + 1 + ((n - k) % n))->position;
        EXPECT_NEAR(internal.x(), external.x() * 0.25, 1e-12);
        EXPECT_NEAR(internal.y(), external.y() * 0.25, 1e-12);
    }

    // Action
    const bool intermediatelyValid = PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        solid, false);

    // Assert
    EXPECT_TRUE(intermediatelyValid);
    delete solid;
}

TEST(BrepExportVariantsTest, given_disk_when_builtWithQuadrilaterals_then_isLaminaOfTriangleFans)
{
    // 1. Arrange
    int n = 10;

    // Action
    PolyhedralBoundedSolid* solid = Tube::createWasherLamina(0.0, 1.5, -1.0,
        n, true);

    // Assert
    expectTopology(solid, n + 2, 3 * n, 2 * n);
    expectFlatLaminaSides(solid, n, 3, -1.0);

    // Action
    _PolyhedralBoundedSolidVertex* vertex1 = solid->findVertex(n + 1);
    _PolyhedralBoundedSolidVertex* vertex2 = solid->findVertex(n + 2);
    const bool intermediatelyValid = PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        solid, false);

    // Assert
    EXPECT_EQ(vertex1->position.x(), 0.0);
    EXPECT_EQ(vertex2->position.z(), -1.0);
    EXPECT_TRUE(intermediatelyValid);
    delete solid;
}

TEST(BrepExportVariantsTest, given_washer_when_builtByDefault_then_hasTwoFacesWithHoles)
{
    // Action
    PolyhedralBoundedSolid* solid = Tube::createWasherLamina(0.5, 2.0, 0.0,
        8);

    // Assert
    expectTopology(solid, 16, 16, 2);

    // Action
    _PolyhedralBoundedSolidFace* face1 = solid->findFace(1);
    _PolyhedralBoundedSolidFace* face2 = solid->findFace(2);

    // Assert
    EXPECT_EQ(face1->boundariesList.size(), 2);
    EXPECT_EQ(face2->boundariesList.size(), 2);
    delete solid;
}
