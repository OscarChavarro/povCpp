#include <fenv.h>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgDyadic.h"

TEST(CsgDyadicTest, PreservesNonRepresentableProducts) {
    // 1. Arrange
    CsgDyadic a,b,product,rounded;
    ASSERT_TRUE(CsgDyadic::fromDouble(0.1,a)); ASSERT_TRUE(CsgDyadic::fromDouble(0.1,b));

    // Action
    const bool multiplied = CsgDyadic::multiply(a,b,product);
    const bool converted = CsgDyadic::fromDouble(0.01,rounded);

    // Assert
    ASSERT_TRUE(multiplied);
    ASSERT_TRUE(converted);
    EXPECT_FALSE(product.equals(rounded));
}

TEST(CsgDyadicTest, PreservesExtremeTerms) {
    // 1. Arrange
    CsgDyadic a,b,sum,recovered;
    ASSERT_TRUE(CsgDyadic::fromDouble(java::Double::MAX_VALUE,a));
    ASSERT_TRUE(CsgDyadic::fromDouble(java::Double::MIN_VALUE,b));

    // Action
    const bool added = CsgDyadic::add(a,b,sum);
    const bool subtracted = CsgDyadic::subtract(sum,a,recovered);

    // Assert
    ASSERT_TRUE(added);
    ASSERT_TRUE(subtracted); EXPECT_TRUE(recovered.equals(b));
}

TEST(CsgDyadicTest, ProductDistributesOverExtremeSum) {
    // 1. Arrange
    CsgDyadic a,b,c,bc,ab,ac,lhs,rhs;
    ASSERT_TRUE(CsgDyadic::fromDouble(java::Double::MAX_VALUE,a));
    ASSERT_TRUE(CsgDyadic::fromDouble(java::Double::MIN_VALUE,b));
    ASSERT_TRUE(CsgDyadic::fromDouble(-0.125,c));

    // Action
    const bool sumAdded = CsgDyadic::add(b,c,bc);
    const bool lhsMultiplied = CsgDyadic::multiply(a,bc,lhs);
    const bool abMultiplied = CsgDyadic::multiply(a,b,ab);
    const bool acMultiplied = CsgDyadic::multiply(a,c,ac);
    const bool rhsAdded = CsgDyadic::add(ab,ac,rhs);

    // Assert
    ASSERT_TRUE(sumAdded);
    ASSERT_TRUE(lhsMultiplied);
    ASSERT_TRUE(abMultiplied);
    ASSERT_TRUE(acMultiplied);
    ASSERT_TRUE(rhsAdded); EXPECT_TRUE(lhs.equals(rhs));
}

TEST(CsgDyadicTest, CancellationGivesZero) {
    // 1. Arrange
    CsgDyadic c,d,ad,recovered;
    ASSERT_TRUE(CsgDyadic::fromDouble(-0.125,c)); ASSERT_TRUE(CsgDyadic::fromDouble(0.75,d));

    // Action
    const bool multiplied = CsgDyadic::multiply(c,d,ad);
    const bool subtracted = CsgDyadic::subtract(ad,ad,recovered);

    // Assert
    ASSERT_TRUE(multiplied);
    ASSERT_TRUE(subtracted); EXPECT_EQ(0,recovered.getSign());
}

TEST(CsgDyadicTest, IndependentRationalMultiProductFixtures) {
    // Action / Assert
    #include "vsdk/toolkit/environment/scene/csg/csg_dyadic_reference.inc"
}

TEST(CsgDyadicTest, SumBeyondTheCapacityIsAtomic) {
    // 1. Arrange
    CsgDyadic high,one,sentinel,result;
    ASSERT_TRUE(CsgDyadic::fromDouble(2,high)); ASSERT_TRUE(CsgDyadic::fromDouble(1,one));
    ASSERT_TRUE(CsgDyadic::fromDouble(17,sentinel));
    for (int i=0;i<16;++i) ASSERT_TRUE(CsgDyadic::multiply(high,high,high));
    result=sentinel;

    // Action
    const bool added = CsgDyadic::add(high,one,result);

    // Assert
    EXPECT_FALSE(added); EXPECT_TRUE(result.equals(sentinel));
}

TEST(CsgDyadicTest, ProductBeyondTheCapacityIsAtomic) {
    // 1. Arrange
    CsgDyadic high,one,sentinel,result,dense,square;
    ASSERT_TRUE(CsgDyadic::fromDouble(2,high)); ASSERT_TRUE(CsgDyadic::fromDouble(1,one));
    ASSERT_TRUE(CsgDyadic::fromDouble(17,sentinel));
    for (int i=0;i<14;++i) ASSERT_TRUE(CsgDyadic::multiply(high,high,high));
    ASSERT_TRUE(CsgDyadic::add(high,one,dense));
    result=sentinel;

    // Action
    const bool fits = CsgDyadic::multiply(dense,dense,square);
    const bool overflows = CsgDyadic::multiply(square,square,result);

    // Assert
    ASSERT_TRUE(fits);
    EXPECT_FALSE(overflows); EXPECT_TRUE(result.equals(sentinel));
}

TEST(CsgDyadicTest, UnsupportedRoundingModeIsAtomic) {
    // 1. Arrange
    CsgDyadic sentinel,result;
    ASSERT_TRUE(CsgDyadic::fromDouble(17,sentinel));
    result=sentinel;
    const int original=fegetround();
    if (fesetround(FE_DOWNWARD)!=0) GTEST_SKIP() << "Rounding mode cannot be changed";

    // Action
    const bool success=CsgDyadic::fromDouble(1.25,result);
    fesetround(original);

    // Assert
    EXPECT_FALSE(success); EXPECT_TRUE(result.equals(sentinel));
}
