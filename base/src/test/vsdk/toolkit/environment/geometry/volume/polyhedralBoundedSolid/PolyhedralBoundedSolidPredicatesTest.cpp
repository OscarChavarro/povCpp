#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Exercises `PolyhedralBoundedSolid::doContainmentTest`, as the
`doContainmentTest` tests of Java's `PolyhedralBoundedSolidPredicatesTest`.
*/
namespace {

/**
As `PolyhedralBoundedSolidTestFixtures.createBoxSolid` of the Java tests.
*/
PolyhedralBoundedSolid* createBoxSolid(double sx, double sy, double sz,
                                       double tx, double ty, double tz)
{
    Box box(Vector3Dd(sx, sy, sz));
    PolyhedralBoundedSolid* solid = box.exportToPolyhedralBoundedSolid();
    Matrix4x4d translation;
    translation = translation.translation(tx, ty, tz);
    PolyhedralBoundedSolidModeler::applyTransformation(solid, translation);
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false);
    return solid;
}

}

TEST(PolyhedralBoundedSolidPredicatesTest, BoxSolidContainmentTestDistinguishesFaces) {
    // 1. Arrange
    // Unit box centered at (2, 0, 0)
    PolyhedralBoundedSolid* solid = createBoxSolid(1, 1, 1, 2, 0, 0);
    double tolerance = 0.01;

    // Action
    const int containment1 = solid->doContainmentTest(Vector3Dd(2, 0, 0), tolerance);
    const int containment2 = solid->doContainmentTest(Vector3Dd(2.5, 0.1, -0.2), tolerance);
    const int containment3 = solid->doContainmentTest(Vector3Dd(2, 0, 0.505), tolerance);
    const int containment4 = solid->doContainmentTest(Vector3Dd(2, 0, 0.6), tolerance);
    const int containment5 = solid->doContainmentTest(Vector3Dd(0, 0, 0), tolerance);

    // Assert
    EXPECT_EQ(containment1, Geometry::INSIDE);
    EXPECT_EQ(containment2, Geometry::LIMIT);
    EXPECT_EQ(containment3, Geometry::LIMIT);
    EXPECT_EQ(containment4, Geometry::OUTSIDE);
    EXPECT_EQ(containment5, Geometry::OUTSIDE);
    delete solid;
}

TEST(PolyhedralBoundedSolidPredicatesTest, PointInTheNotchOfANonConvexSolidIsOutside) {
    // 1. Arrange
    // Profile of [MANT1986].4 in the XZ plane, extruded along Y
    // from y = 0.4 to y = 0; its top has a notch between x = 0.37 and
    // x = 0.60 down to z = 0.30
    PolyhedralBoundedSolid* solid =
        SimpleTestGeometryLibrary::createTestObjectMANT1986_1();
    double tolerance = 0.001;

    // Action
    const int containment1 = solid->doContainmentTest(Vector3Dd(0.48, 0.2, 0.40), tolerance);
    const int containment2 = solid->doContainmentTest(Vector3Dd(0.48, 0.2, 0.20), tolerance);
    const int containment3 = solid->doContainmentTest(Vector3Dd(0.90, 0.2, 0.40), tolerance);
    const int containment4 = solid->doContainmentTest(Vector3Dd(0.48, 0.2, 0.30), tolerance);

    // Assert
    EXPECT_EQ(containment1, Geometry::OUTSIDE);
    EXPECT_EQ(containment2, Geometry::INSIDE);
    EXPECT_EQ(containment3, Geometry::INSIDE);
    EXPECT_EQ(containment4, Geometry::LIMIT);
    delete solid;
}
