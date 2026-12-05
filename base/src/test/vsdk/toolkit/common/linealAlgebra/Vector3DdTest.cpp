#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

TEST(Vector3DdTest, CrossAndNormalize) {
    // Action
    Vector3Dd c = Vector3Dd(1,0,0).crossProduct(Vector3Dd(0,1,0));
    const Vector3Dd normalized = Vector3Dd(3,4,12).normalized();
    const Vector3Dd product = Vector3Dd(3,4,12).multiply(1.0/13.0);

    // Assert
    EXPECT_TRUE(c.epsilonEquals(Vector3Dd(0,0,1), 1e-9));
    EXPECT_TRUE(normalized.epsilonEquals(product, 1e-12));
}

TEST(Vector3DdTest, NormalizeHandlesZerosAndSmallValues) {
    // 1. Arrange
    const Vector3Dd zero(0.0, 0.0, 0.0);
    const Vector3Dd tiny(VSDK::EPSILON / 2.0, 0.0, 0.0);
    const Vector3Dd small(0.0, 2.0 * VSDK::EPSILON, 0.0);

    // Action
    const Vector3Dd ofZero = zero.normalized();
    const Vector3Dd ofTiny = tiny.normalized();
    const Vector3Dd ofSmall = small.normalized();

    // Assert
    EXPECT_TRUE(ofZero == zero);
    EXPECT_TRUE(ofTiny == tiny);
    EXPECT_TRUE(ofSmall.epsilonEquals(Vector3Dd(0.0, 1.0, 0.0), 1e-12));
}

TEST(Vector3DdTest, LengthsAndDistances) {
    // 1. Arrange
    const Vector3Dd a(1.0, -2.0, 2.0);
    const Vector3Dd b(4.0, 2.0, 2.0);

    // Action
    const double lengthSquared = a.lengthSquared();
    const double manhattanLength = a.manhattanLength();
    const double distance1 = a.distance(b);
    const double distanceSquared = a.distanceSquared(b);
    const double distance2 = a.distance(b);
    const Vector3Dd difference = b.subtract(a);

    // Assert
    EXPECT_EQ(lengthSquared, 9.0);
    EXPECT_EQ(manhattanLength, 5.0);
    EXPECT_EQ(distance1, 5.0);
    EXPECT_EQ(distanceSquared, 25.0);
    EXPECT_EQ(distance2, difference.length());
}

TEST(Vector3DdTest, MultiplyByInverseKeepsSmallDivisors) {
    // 1. Arrange
    const Vector3Dd v(2.0, 4.0, -6.0);
    // The factor is computed once: x * (1 / s), not x / s
    const double s = 3.0;

    // Action
    const Vector3Dd scaled = v.multiplyByInverse(2.0, 1e-6);
    const Vector3Dd multiplyByInverse1 = v.multiplyByInverse(1e-7, 1e-6);
    const Vector3Dd multiplyByInverse2 = v.multiplyByInverse(-1e-7, 1e-6);
    const Vector3Dd multiplyByInverse3 = Vector3Dd(1.0, 0.0, 0.0).multiplyByInverse(s, 1e-6);

    // Assert
    EXPECT_EQ(scaled.x(), 1.0);
    EXPECT_EQ(scaled.y(), 2.0);
    EXPECT_EQ(scaled.z(), -3.0);
    EXPECT_TRUE(multiplyByInverse1 == v);
    EXPECT_TRUE(multiplyByInverse2 == v);
    EXPECT_EQ(multiplyByInverse3.x(), (1.0 / s) * 1.0);
}

TEST(Vector3DdTest, NormalizedWithEpsilon) {
    // 1. Arrange
    const double factor = 1.0 / 13.0;
    const Vector3Dd tiny(1e-8, 0.0, 0.0);

    // Action
    const Vector3Dd n = Vector3Dd(3.0, 4.0, 12.0).normalized(1e-6);
    const Vector3Dd normalized = tiny.normalized(1e-6);

    // Assert
    EXPECT_EQ(n.x(), factor * 3.0);
    EXPECT_EQ(n.y(), factor * 4.0);
    EXPECT_EQ(n.z(), factor * 12.0);
    EXPECT_TRUE(normalized == tiny);
}

TEST(Vector3DdTest, DominantAxis) {
    // Action
    const int dominantAxis1 = Vector3Dd(-5.0, 1.0, 2.0).dominantAxis();
    const int dominantAxis2 = Vector3Dd(1.0, -5.0, 2.0).dominantAxis();
    const int dominantAxis3 = Vector3Dd(1.0, 2.0, -5.0).dominantAxis();
    const int dominantAxis4 = Vector3Dd(3.0, -3.0, 3.0).dominantAxis();
    const int dominantAxis5 = Vector3Dd(1.0, 3.0, -3.0).dominantAxis();

    // Assert
    EXPECT_EQ(dominantAxis1, 0);
    EXPECT_EQ(dominantAxis2, 1);
    EXPECT_EQ(dominantAxis3, 2);
    EXPECT_EQ(dominantAxis4, 0);
    EXPECT_EQ(dominantAxis5, 1);
}

TEST(Vector3DdTest, AssignmentReplacesValue) {
    // 1. Arrange
    Vector3Dd v(1.0, 2.0, 3.0);

    // Action
    v = v.withY(5.0);

    // Assert
    EXPECT_TRUE(v == Vector3Dd(1.0, 5.0, 3.0));
}

TEST(Vector3DdTest, IndexedComponentsMatchNamedAccessors)
{
    // 1. Arrange
    const Vector3Dd value(1.5, -2.0, 3.25);
    const Vector3Dd copied(value);

    // Action
    const double x = value.x();
    const double component1 = value.component(0);
    const double y = value.y();
    const double component2 = value.component(1);
    const double z = value.z();
    const double component3 = value.component(2);
    const double component4 = value.component(2);
    const double component5 = copied.component(2);

    // Assert
    EXPECT_DOUBLE_EQ(x, component1);
    EXPECT_DOUBLE_EQ(y, component2);
    EXPECT_DOUBLE_EQ(z, component3);
    EXPECT_DOUBLE_EQ(component4, component5);
}

// Only the direction counts, however near the vector is to the z axis
TEST(Vector3DdTest, SphericalThetaIsExactNearTheAxis) {
    // 1. Arrange
    const double pi = 3.14159265358979323846;

    // Action / Assert
    EXPECT_NEAR(Vector3Dd(1.0e-7, 0, 0).obtainSphericalThetaAngle(), 0.0, 1.0e-12);
    EXPECT_NEAR(Vector3Dd(-1.0e-7, 0, 5).obtainSphericalThetaAngle(), pi, 1.0e-12);
    EXPECT_NEAR(Vector3Dd(0, 1.0e-9, 0).obtainSphericalThetaAngle(), pi / 2, 1.0e-12);
    EXPECT_NEAR(Vector3Dd(0, -1.0e-9, 0).obtainSphericalThetaAngle(), 3 * pi / 2, 1.0e-12);
    EXPECT_NEAR(Vector3Dd(1.0e-8, 1.0e-8, 1).obtainSphericalThetaAngle(), pi / 4, 1.0e-12);
    EXPECT_NEAR(Vector3Dd(0, 0, 3).obtainSphericalThetaAngle(), 0.0, 1.0e-12);
}
