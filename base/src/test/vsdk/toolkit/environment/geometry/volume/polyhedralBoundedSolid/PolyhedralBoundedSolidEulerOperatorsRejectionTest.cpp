#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

// Euler operators with arguments which they can not use: the high level ones
// return false, and the solid stays as it was.
typedef PolyhedralBoundedSolidEulerOperators Operators;

static const int NONE = 999;

static _PolyhedralBoundedSolidHalfEdge *firstHalfEdge(PolyhedralBoundedSolid *solid, int face) {
    return solid->getPolygonsList().get(face)->boundariesList.get(0)->boundaryStartHalfEdge;
}

static void expectUnchangedBox(PolyhedralBoundedSolid *solid) {
    EXPECT_EQ(8, (int)solid->getVerticesList().size());
    EXPECT_EQ(12, (int)solid->getEdgesList().size());
    EXPECT_EQ(6, (int)solid->getPolygonsList().size());
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, EdgesOfTwoFacesAreRejected) {
    // 1. Arrange
    Box box(1, 2, 3);
    PolyhedralBoundedSolid *solid = box.exportToPolyhedralBoundedSolid();
    _PolyhedralBoundedSolidHalfEdge *first = firstHalfEdge(solid, 0);
    _PolyhedralBoundedSolidHalfEdge *other = firstHalfEdge(solid, 1);
    const int face1 = solid->getPolygonsList().get(0)->id;
    const int face2 = solid->getPolygonsList().get(1)->id;
    const int a = first->startingVertex->id, b = first->next()->startingVertex->id;
    const int c = other->startingVertex->id, d = other->next()->startingVertex->id;

    // Action
    const bool split = Operators::mef(solid, face1, face2, a, b, c, d, 100);
    const bool ring = Operators::kemr(solid, face1, face2, a, b, c, d);
    const bool merged = Operators::kfmrh(solid, face1, face1);

    // Assert
    EXPECT_FALSE(split);
    EXPECT_FALSE(ring);
    EXPECT_FALSE(merged);
    expectUnchangedBox(solid);
    delete solid;
}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, UnknownFacesAndVerticesAreRejected) {
    // 1. Arrange
    Box box(1, 2, 3);
    PolyhedralBoundedSolid *solid = box.exportToPolyhedralBoundedSolid();
    _PolyhedralBoundedSolidHalfEdge *first = firstHalfEdge(solid, 0);
    const int face = solid->getPolygonsList().get(0)->id;
    const int a = first->startingVertex->id, b = first->next()->startingVertex->id;

    // Action / Assert
    EXPECT_FALSE(Operators::smev(solid, NONE, a, 100, Vector3Dd(0, 0, 0)));
    EXPECT_FALSE(Operators::smev(solid, face, NONE, 100, Vector3Dd(0, 0, 0)));
    EXPECT_FALSE(Operators::smef(solid, NONE, a, b, 100));
    EXPECT_FALSE(Operators::smef(solid, face, a, NONE, 100));
    EXPECT_FALSE(Operators::mef(solid, face, NONE, a, b, a, b, 100));
    EXPECT_FALSE(Operators::mef(solid, face, face, a, NONE, a, b, 100));
    EXPECT_FALSE(Operators::kemr(solid, NONE, face, a, b, b, a));
    EXPECT_FALSE(Operators::kfmrh(solid, face, NONE));
    expectUnchangedBox(solid);
    delete solid;
}

TEST(PolyhedralBoundedSolidEulerOperatorsRejectionTest, AValidSplitIsAccepted) {
    // 1. Arrange
    Box box(1, 2, 3);
    PolyhedralBoundedSolid *solid = box.exportToPolyhedralBoundedSolid();
    _PolyhedralBoundedSolidHalfEdge *first = firstHalfEdge(solid, 0);
    const int face = solid->getPolygonsList().get(0)->id;

    // Action
    const bool split = Operators::smef(solid, face, first->startingVertex->id,
        first->next()->next()->startingVertex->id, 100);

    // Assert
    EXPECT_TRUE(split);
    EXPECT_EQ(7, (int)solid->getPolygonsList().size());
    delete solid;
}
