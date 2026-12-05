#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetNullEdgesConnector.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Connect ([MANT1988].15.7) and finish ([MANT1988].15.15) stages over pairs of
boxes: no end of the curve is left loose, and the result has the expected
faces, edges and vertices.
*/
namespace {

typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidTestFixtures Fixtures;

/** Releases the solids. */
PolyhedralBoundedSolidTopologySummary operate(PolyhedralBoundedSolid* a,
    PolyhedralBoundedSolid* b, int op, bool* outValid)
{
    PolyhedralBoundedSolid* result = Modeler::setOp(a, b, op);

    EXPECT_EQ(0, _PolyhedralBoundedSolidSetNullEdgesConnector
        ::getLastLooseEndCount());
    EXPECT_STREQ("normal-pipeline",
        Modeler::getLastSetOpResultPath()->c_str());
    *outValid =
        PolyhedralBoundedSolidValidationEngine::validateStrict(result);
    PolyhedralBoundedSolidTopologySummary summary =
        PolyhedralBoundedSolidTopologySummary::from(result);
    delete result;
    delete a;
    delete b;
    return summary;
}

void expectCounts(const PolyhedralBoundedSolidTopologySummary& s,
    int faces, int edges, int vertices)
{
    EXPECT_EQ(faces, s.getFaceCount());
    EXPECT_EQ(edges, s.getEdgeCount());
    EXPECT_EQ(vertices, s.getVertexCount());
    EXPECT_EQ(1, s.getShellCount());
    EXPECT_FALSE(s.hasUniversalContradiction()) << s.toString().c_str();
}

}

TEST(PolyhedralBoundedSolidSetConnectFinishTest, CrossingBoxesUnion) {
    // 1. Arrange
    bool valid = false;

    // Action
    PolyhedralBoundedSolidTopologySummary s = operate(
        Fixtures::createBoxSolid(1,1,1, 0,0,0),
        Fixtures::createBoxSolid(1,1,1, 0.5,0.3,0.2),
        Modeler::UNION, &valid);

    // Assert
    EXPECT_TRUE(valid);
    expectCounts(s, 12, 30, 20);
}

TEST(PolyhedralBoundedSolidSetConnectFinishTest, CrossingBoxesIntersection) {
    // 1. Arrange
    bool valid = false;

    // Action
    PolyhedralBoundedSolidTopologySummary s = operate(
        Fixtures::createBoxSolid(1,1,1, 0,0,0),
        Fixtures::createBoxSolid(1,1,1, 0.5,0.3,0.2),
        Modeler::INTERSECTION, &valid);

    // Assert
    EXPECT_TRUE(valid);
    expectCounts(s, 6, 12, 8);
}

TEST(PolyhedralBoundedSolidSetConnectFinishTest, CrossingBoxesSubtract) {
    // 1. Arrange
    bool valid = false;

    // Action
    PolyhedralBoundedSolidTopologySummary s = operate(
        Fixtures::createBoxSolid(1,1,1, 0,0,0),
        Fixtures::createBoxSolid(1,1,1, 0.5,0.3,0.2),
        Modeler::SUBTRACT, &valid);

    // Assert
    EXPECT_TRUE(valid);
    expectCounts(s, 9, 21, 14);
}

TEST(PolyhedralBoundedSolidSetConnectFinishTest, ThroughBoxUnionHasTwoCurves) {
    // 1. Arrange
    bool valid = false;

    // Action
    PolyhedralBoundedSolidTopologySummary s = operate(
        Fixtures::createBoxSolid(1,1,1, 0,0,0),
        Fixtures::createBoxSolid(0.4,0.4,2, 0.1,0.1,0),
        Modeler::UNION, &valid);

    // Assert
    EXPECT_TRUE(valid);
    expectCounts(s, 16, 36, 24);
}
