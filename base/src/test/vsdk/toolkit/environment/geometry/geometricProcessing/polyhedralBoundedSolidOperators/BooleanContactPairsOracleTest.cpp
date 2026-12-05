#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanContactPairs.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Set operations on the pairs of solids with many simultaneous contacts of
`BooleanContactPairs`, compared with their exact volume.

Traceability: [MANT1988] Ch. 15 (set operations), Sec. 13.3 (volume as
integral property).
C++ counterpart of Java's `BooleanContactPairsOracleTest`.
*/
namespace {

typedef PolyhedralBoundedSolidVolumeOracle Oracle;

/** Bound of the area of the faces that nearly coincide in a pair. */
const double CONTACT_AREA = 4;

class BooleanContactPairsOracleTest : public ::testing::TestWithParam<int>
{
};

}

TEST_P(BooleanContactPairsOracleTest, ResultIsValidAndHasTheExactVolume) {
    // 1. Arrange
    BooleanContactPairs::Pair pair = BooleanContactPairs::get(GetParam());
    PolyhedralBoundedSolid* solidA = pair.shapeA.toSolid();
    PolyhedralBoundedSolid* solidB = pair.shapeB.toSolid();
    // Faces closer than the tolerance are one face for the kernel, which
    // changes the volume by the area of the contact times the distance
    double tolerance = !pair.insideToleranceBand ? 1e-9 : CONTACT_AREA *
        PolyhedralBoundedSolidNumericPolicy::forSolids(solidA, solidB)
            .bigEpsilon();

    // Action
    PolyhedralBoundedSolid* result = pair.apply(solidA, solidB);

    // Assert
    EXPECT_NEAR(pair.shapeA.volume(), Oracle::solidVolume(solidA), 1e-9);
    EXPECT_NEAR(pair.shapeB.volume(), Oracle::solidVolume(solidB), 1e-9);
    EXPECT_NEAR(pair.expectedVolume(), Oracle::solidVolume(result),
        tolerance) << pair.name.c_str();
    EXPECT_TRUE(PolyhedralBoundedSolidModeler::isEmptyResult(result) ||
        PolyhedralBoundedSolidValidationEngine::validateStrict(result));
    delete result;
    delete solidA;
    delete solidB;
}

INSTANTIATE_TEST_SUITE_P(Pairs, BooleanContactPairsOracleTest,
    ::testing::Range(0, (int)BooleanContactPairs::COUNT));
