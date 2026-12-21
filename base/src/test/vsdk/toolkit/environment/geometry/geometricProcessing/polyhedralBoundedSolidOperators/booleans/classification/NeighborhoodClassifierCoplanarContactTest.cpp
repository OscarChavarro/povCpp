#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Contacts of vertices with coplanar faces ([MANT1988] Ch. 15.6.1 and 15.6.2):
a vertex of one solid lies on a face of the other, or two faces overlap on
one plane. The resulting B-rep is valid and has the expected topology.

Mapping to the figures of the book:
- Figure 15.9, pair with coplanar faces that touch: touching boxes.
- Figure 15.10, vertex of A on an edge of the coplanar face of B: boxes
  shifted half a unit.
- Figure 15.11, partial overlap of coplanar faces: stacked blocks.
- Figure 15.12, coplanar vertex with sectors that cross the boundary: the
  L-shaped pair of Sec. 15.1.
C++ counterpart of Java's `NeighborhoodClassifierCoplanarContactTest`.
*/
namespace {

typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidTestFixtures Fixtures;
typedef PolyhedralBoundedSolidValidationEngine Engine;

/** The operands are released; the result is owned by the caller. */
PolyhedralBoundedSolid* operate(
    java::ArrayList<PolyhedralBoundedSolid*> pair, int op)
{
    PolyhedralBoundedSolid* result = Modeler::setOp(pair.get(0),
        pair.get(1), op);

    delete pair.get(0);
    delete pair.get(1);
    return result;
}

long eulerCharacteristic(PolyhedralBoundedSolid* solid)
{
    return (long)solid->getVerticesList().size() -
        (long)solid->getEdgesList().size() +
        (long)solid->getPolygonsList().size();
}

}

TEST(NeighborhoodClassifierCoplanarContactTest, TouchingBoxesUnionIsOneGluedBox) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> pair =
        Fixtures::createTouchingBoxPair();

    // Action
    PolyhedralBoundedSolid* result = operate(pair, Modeler::UNION);

    // Assert
    EXPECT_TRUE(Engine::validateStrict(result));
    EXPECT_EQ(2, eulerCharacteristic(result));
    EXPECT_NEAR(2.0, PolyhedralBoundedSolidVolumeOracle::solidVolume(result),
        1e-12);
    delete result;
}

TEST(NeighborhoodClassifierCoplanarContactTest, HalfOffsetTouchingBoxesUnionIsValid) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> pair;
    pair.add(Fixtures::createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
    pair.add(Fixtures::createBoxSolid(1.0, 1.0, 1.0, 1.0, 0.0, 0.5));

    // Action
    PolyhedralBoundedSolid* result = operate(pair, Modeler::UNION);

    // Assert
    EXPECT_TRUE(Engine::validateIntermediate(result, false));
    EXPECT_EQ(2, eulerCharacteristic(result));
    delete result;
}

TEST(NeighborhoodClassifierCoplanarContactTest, PartiallyOverlappingFacesIntersectionIsALamina) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> pair =
        CsgSampleCorpusFixtures::createPair(STACKED_BLOCKS);

    // Action
    PolyhedralBoundedSolid* result = operate(pair, Modeler::INTERSECTION);

    // Assert
    EXPECT_TRUE(Engine::validateIntermediate(result, false));
    EXPECT_EQ(2, result->getPolygonsList().size());
    EXPECT_EQ(4, result->getVerticesList().size());
    delete result;
}

TEST(NeighborhoodClassifierCoplanarContactTest, LShapedExternalContactUnionIsValid) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> pair =
        Fixtures::createMant1988_15_1Pair();

    // Action
    PolyhedralBoundedSolid* result = operate(pair, Modeler::UNION);

    // Assert
    EXPECT_TRUE(Engine::validateIntermediate(result, false));
    EXPECT_EQ(2, eulerCharacteristic(result));
    delete result;
}

TEST(NeighborhoodClassifierCoplanarContactTest, ClassicReferencePairIntersectionAndSubtractAreValid) {
    // 1. Arrange
    const int ops[] = { Modeler::INTERSECTION, Modeler::SUBTRACT };

    for ( int op : ops ) {
        // Action
        PolyhedralBoundedSolid* result = operate(
            Fixtures::createMant1988_15_1Pair(), op);

        // Assert
        EXPECT_TRUE(Engine::validateIntermediate(result, false));
        EXPECT_GT(result->getPolygonsList().size(), 0);
        delete result;
    }
}
