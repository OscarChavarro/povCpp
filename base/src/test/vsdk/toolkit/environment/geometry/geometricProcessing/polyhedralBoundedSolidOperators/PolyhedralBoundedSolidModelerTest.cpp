#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

// C++ port of the sweep cases of Java's PolyhedralBoundedSolidModelerTest
// (environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators).
// Traceability: [MANT1988] Ch. 12 (sweeps).

// Sweeps the wire (0, start), (1, middle), (4, end) around the X axis and
// compares the solid with its frustums.
static void
checkSweptWire(double start, double middle, double end, int vertices)
{
    // 1. Arrange
    const int sides = 12;
    PolyhedralBoundedSolid solid;
    PolyhedralBoundedSolidEulerOperators::mvfs(&solid, Vector3Dd(0, start, 0), 1, 1);
    PolyhedralBoundedSolidEulerOperators::smev(&solid, 1, 1, 2, Vector3Dd(1, middle, 0));
    PolyhedralBoundedSolidEulerOperators::smev(&solid, 1, 2, 3, Vector3Dd(4, end, 0));
    const double unitArea = sides / 2.0 * java::Math::sin(2 * java::Math::PI / sides);
    const double expected = unitArea / 3 * (
        (start * start + start * middle + middle * middle) +
        3 * (middle * middle + middle * end + end * end));

    // Action
    PolyhedralBoundedSolidModeler::rotationalSweepExtrudeWireAroundXAxis(&solid, sides);

    // Assert
    EXPECT_EQ(vertices, solid.getVerticesList().size());
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(&solid));
    EXPECT_NEAR(expected, java::Math::abs(
        PolyhedralBoundedSolidVolumeOracle::solidVolume(&solid)), 1e-9);
}

TEST(PolyhedralBoundedSolidModelerTest, given_aWireAwayFromTheAxis_when_swept_then_isTheSolidOfItsFrustums)
{
    // 1. Arrange / Action / Assert
    checkSweptWire(1, 2, 1, 36);
}

TEST(PolyhedralBoundedSolidModelerTest, given_aWireWithItsStartOnTheAxis_when_swept_then_isTheSolidOfItsFrustums)
{
    // 1. Arrange / Action / Assert
    checkSweptWire(0, 2, 1, 25);
}

TEST(PolyhedralBoundedSolidModelerTest, given_aWireWithItsEndOnTheAxis_when_swept_then_isTheSolidOfItsFrustums)
{
    // 1. Arrange / Action / Assert
    checkSweptWire(1, 2, 0, 25);
}

TEST(PolyhedralBoundedSolidModelerTest, given_aWireWithBothEndsOnTheAxis_when_swept_then_isTheSolidOfItsFrustums)
{
    // 1. Arrange / Action / Assert
    checkSweptWire(0, 2, 0, 14);
}
