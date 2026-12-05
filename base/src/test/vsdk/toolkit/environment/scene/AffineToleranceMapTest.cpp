#include <fenv.h>
#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/AffineToleranceMap.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

TEST(AffineToleranceMapTest, EnclosesInverseImagesAndDoesNotMutateOnFailure) {
    // 1. Arrange
    const Matrix4x4d forward=Matrix4x4d().translation(4,-1,2).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,0.5)).multiply(Matrix4x4d().scale(-2,1,0.5));
    const Matrix4x4d inverse=Matrix4x4d().scale(-0.5,1,2).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,-0.5)).multiply(Matrix4x4d().translation(-4,1,-2));
    const Vector3Dd point(4.3,-0.7,2.1);
    Vector3Dd center;
    double bound=0;
    double inner=-1;

    // Action
    const AffinePlacementStatus status1 =
        AffineToleranceMap::map(forward,point,0.4,center,bound,&inner);

    // Assert
    ASSERT_EQ(AffinePlacementStatus::Valid,status1);
    ASSERT_GT(inner,0);
    for (int x=-1;x<=1;++x) for (int y=-1;y<=1;++y) for (int z=-1;z<=1;++z) {
        const double length=java::Math::sqrt(double(x*x+y*y+z*z));
        if (length==0) continue;
        const Vector3Dd sample=point.add(Vector3Dd(x,y,z).multiply(0.4/length));
        EXPECT_LE(inverse.multiply(sample).subtract(center).length(),bound);
        const Vector3Dd childSample=center.add(Vector3Dd(x,y,z).multiply(inner/length));
        EXPECT_LE(forward.multiply(childSample).subtract(point).length(),0.4);
    }

    // Action
    center=Vector3Dd(7,8,9); bound=42;
    const AffinePlacementStatus status2 =
        AffineToleranceMap::map(Matrix4x4d().scale(0,1,1),point,0.4,center,bound);

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Indeterminate,status2);
    EXPECT_DOUBLE_EQ(7,center.x()); EXPECT_DOUBLE_EQ(42,bound);

    // Action
    const AffinePlacementStatus status3 = AffineToleranceMap::map(forward,point,-1,center,bound);

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Invalid,status3);
    EXPECT_DOUBLE_EQ(7,center.x()); EXPECT_DOUBLE_EQ(42,bound);
}

TEST(AffineToleranceMapTest, NearSingularMappingPreservesFailureOutputs) {
    // 1. Arrange
    // The exact determinant of these binary64 entries is zero, but the rounded
    // products cannot decide its sign.
    const Matrix4x4d nearlySingular=Matrix4x4d::identityMatrix().withVal(0,0,0.1).withVal(0,1,0.3)
        .withVal(1,0,0.2).withVal(1,1,0.6);
    Vector3Dd point(7,8,9); double tolerance=42;
    // An exactly representable determinant 2^-52 is decided, however small.
    const Matrix4x4d tiny=Matrix4x4d::identityMatrix().withVal(0,0,1).withVal(0,1,1)
        .withVal(1,0,1).withVal(1,1,java::Math::nextAfter(1,2));

    // Action
    const AffinePlacementStatus status1 =
        AffineToleranceMap::map(nearlySingular,Vector3Dd(),0.1,point,tolerance);

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Indeterminate,status1);
    EXPECT_DOUBLE_EQ(7,point.x()); EXPECT_DOUBLE_EQ(42,tolerance);

    // Action
    const AffinePlacementStatus status2 =
        AffineToleranceMap::map(tiny,Vector3Dd(),0.1,point,tolerance);

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Valid,status2);
}

TEST(AffineToleranceMapTest, EnclosesSamplesAcrossScalesAndShears) {
    // 1. Arrange
    const double scales[4]={0.01,0.5,2,100};

    // Action / Assert
    for (int i=0;i<4;++i) for (int j=0;j<4;++j) {
        const double sx=scales[i], sy=scales[j], sz=(i%2 ? -1.5 : 1.5);
        const Matrix4x4d forward=Matrix4x4d().translation(5,-3,2).multiply(
            Matrix4x4d::identityMatrix().withVal(0,1,0.75).withVal(1,2,-0.25)).multiply(
            Matrix4x4d().scale(sx,sy,sz));
        const Matrix4x4d inverse=Matrix4x4d().scale(1/sx,1/sy,1/sz).multiply(
            Matrix4x4d::identityMatrix().withVal(0,1,-0.75).withVal(1,2,0.25).withVal(0,2,-0.1875)).multiply(
            Matrix4x4d().translation(-5,3,-2));
        const Vector3Dd point(5.25,-3.5,2.125);
        Vector3Dd center; double outer=0, inner=-1;
        ASSERT_EQ(AffinePlacementStatus::Valid,AffineToleranceMap::map(forward,point,0.25,center,outer,&inner));
        ASSERT_GT(inner,0);
        for (int x=-1;x<=1;++x) for (int y=-1;y<=1;++y) for (int z=-1;z<=1;++z) {
            const double length=java::Math::sqrt(double(x*x+y*y+z*z));
            if (length==0) continue;
            const Vector3Dd direction=Vector3Dd(x,y,z).multiply(1/length);
            const Vector3Dd parentSample=point.add(direction.multiply(0.25));
            EXPECT_LE(inverse.multiply(parentSample).subtract(center).length(),outer);
            const Vector3Dd childSample=center.add(direction.multiply(inner));
            EXPECT_LE(forward.multiply(childSample).subtract(point).length(),0.25);
        }
    }
}

TEST(AffineToleranceMapTest, RejectsUnsupportedRoundingWithoutChangingOutputs) {
    // 1. Arrange
    const int original=fegetround();
    if (fesetround(FE_DOWNWARD)!=0) GTEST_SKIP() << "Rounding mode cannot be changed";
    Vector3Dd center(7,8,9); double outer=42, inner=17;

    // Action
    const AffinePlacementStatus status=AffineToleranceMap::map(Matrix4x4d().translation(1,2,3),
        Vector3Dd(4,5,6),0.1,center,outer,&inner);
    fesetround(original);

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Unsupported,status);
    EXPECT_DOUBLE_EQ(7,center.x()); EXPECT_DOUBLE_EQ(42,outer); EXPECT_DOUBLE_EQ(17,inner);
}
