#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgExactArithmetic.h"

TEST(CsgExactArithmeticTest, ComparesDyadicProductsAndAffineEndpointsExactly) {
    // Action
    const bool equalProducts1 = CsgExactArithmetic::equalProducts(0.5,6,3,1);
    const bool equalProducts2 = CsgExactArithmetic::equalProducts(0.1,0.1,0.01,1);
    const bool equalProducts3 =
        CsgExactArithmetic::equalProducts(java::Double::MIN_VALUE,2,java::Math::scalb(java::Double::MIN_VALUE,1),1);
    const bool equalProducts4 = CsgExactArithmetic::equalProducts(java::Double::MIN_VALUE,0.5,0,1);
    const bool equalProducts5 =
        CsgExactArithmetic::equalProducts(java::Double::MAX_VALUE,2,2,java::Double::MAX_VALUE);
    const bool equalProducts6 =
        CsgExactArithmetic::equalProducts(java::Double::MAX_VALUE,2,java::Double::MAX_VALUE,1);
    const bool equalAffine1 = CsgExactArithmetic::equalAffine(2,3,-5,1,1,0);
    const bool equalAffine2 =
        CsgExactArithmetic::equalAffine(1,java::Double::MAX_VALUE,1,1,java::Double::MAX_VALUE,0);
    const bool equalProducts7 = CsgExactArithmetic::equalProducts(java::Double::NaN,1,1,1);

    // Assert
    EXPECT_TRUE(equalProducts1);
    EXPECT_FALSE(equalProducts2);
    EXPECT_TRUE(equalProducts3);
    EXPECT_FALSE(equalProducts4);
    EXPECT_TRUE(equalProducts5);
    EXPECT_FALSE(equalProducts6);
    EXPECT_TRUE(equalAffine1);
    EXPECT_FALSE(equalAffine2);
    EXPECT_FALSE(equalProducts7);
}

TEST(CsgExactArithmeticTest, IndependentExactRationalFixtures) {
    // Action / Assert
    #include "vsdk/toolkit/environment/scene/csg/csg_exact_reference.inc"
}
