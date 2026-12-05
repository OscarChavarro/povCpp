#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CellSolid.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidFaceTriangulator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
Division in triangles of the faces of a result whose vertices are not on one
plane. It used to cut the first corner with some area, also a reflex one,
which left a triangle upside down over the next one.
C++ counterpart of Java's `FaceTriangulatorTest`.
*/
namespace {

typedef _PolyhedralBoundedSolidFaceTriangulator Triangulator;

/** Raises the corners of the upper side so that it is not a plane. */
PolyhedralBoundedSolid* withBentTop(const CellSolid& cells)
{
    PolyhedralBoundedSolid* solid = cells.toSolid(Matrix4x4d());

    for ( long i = 0; i < solid->getVerticesList().size(); i++ ) {
        _PolyhedralBoundedSolidVertex* v = solid->getVerticesList().get(i);
        Vector3Dd p = v->position;
        if ( p.z() > 0.5 ) {
            v->position = Vector3Dd(p.x(), p.y(),
                p.z() + 0.01 * p.x() * p.y());
        }
    }
    return solid;
}

_PolyhedralBoundedSolidFace* topOf(PolyhedralBoundedSolid* solid)
{
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        if ( face->containingPlaneNormal().z() > 0.5 ) {
            return face;
        }
    }
    ADD_FAILURE() << "the solid has no upper side";
    return nullptr;
}

/** Area of the triangles on top, seen from above; none may look down. */
double areaOfTriangles(PolyhedralBoundedSolid* solid)
{
    double area = 0.0;

    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop =
            solid->getPolygonsList().get(i)->boundariesList.get(0);
        if ( loop->halfEdgesList.size() != 3 ) {
            continue;
        }
        Vector3Dd p = loop->halfEdgesList.get(0)->startingVertex->position;
        Vector3Dd q = loop->halfEdgesList.get(1)->startingVertex->position;
        Vector3Dd r = loop->halfEdgesList.get(2)->startingVertex->position;
        double twice = q.subtract(p).crossProduct(r.subtract(p)).z();
        EXPECT_GT(twice, 0.0);
        area += twice / 2.0;
    }
    return area;
}

}

TEST(FaceTriangulatorTest, BentFaceWithAReflexCornerNoTriangleIsUpsideDown) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = withBentTop(
        CellSolid::ofBox(0, 0, 0, 2, 1, 1).withBox(0, 1, 0, 1, 2, 1));

    // Action
    int added = Triangulator::triangulate(solid, topOf(solid));

    // Assert
    EXPECT_EQ(3, added);
    EXPECT_NEAR(3.0, areaOfTriangles(solid), 1.0e-12);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(
        solid));
    delete solid;
}

TEST(FaceTriangulatorTest, BentFaceWithAHoleTheHoleStaysOpen) {
    // 1. Arrange
    CellSolid frame = CellSolid::ofBox(0, 0, 0, 3, 3, 1);
    frame.set(1, 1, 0, 2, 2, 1, false);
    PolyhedralBoundedSolid* solid = withBentTop(frame);

    // Action
    int added = Triangulator::triangulate(solid, topOf(solid));

    // Assert
    EXPECT_EQ(7, added);
    EXPECT_NEAR(8.0, areaOfTriangles(solid), 1.0e-12);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(
        solid));
    delete solid;
}

TEST(FaceTriangulatorTest, BentFaceWithTwoHolesBothStayOpen) {
    // 1. Arrange
    CellSolid grid = CellSolid::ofBox(0, 0, 0, 4, 4, 1);
    grid.set(1, 1, 0, 2, 2, 1, false);
    grid.set(2, 2, 0, 3, 3, 1, false);
    grid.set(1, 2, 0, 2, 3, 1, false);
    CellSolid twoHoles = CellSolid::ofBox(0, 0, 0, 4, 4, 1);
    twoHoles.set(1, 0, 0, 2, 1, 1, false);
    twoHoles.set(1, 2, 0, 2, 3, 1, false);

    // Action
    PolyhedralBoundedSolid* oneWideHole = withBentTop(grid);
    Triangulator::triangulate(oneWideHole, topOf(oneWideHole));
    PolyhedralBoundedSolid* notchAndHole = withBentTop(twoHoles);
    Triangulator::triangulate(notchAndHole, topOf(notchAndHole));

    // Assert
    EXPECT_NEAR(13.0, areaOfTriangles(oneWideHole), 1.0e-12);
    EXPECT_NEAR(14.0, areaOfTriangles(notchAndHole), 1.0e-12);
    delete oneWideHole;
    delete notchAndHole;
}
