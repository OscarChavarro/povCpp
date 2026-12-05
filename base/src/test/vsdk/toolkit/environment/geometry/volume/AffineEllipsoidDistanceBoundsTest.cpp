#include <fenv.h>
#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBounds.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(AffineEllipsoidDistanceBoundsTest, AxisAndShearEncloseKnownDistances) {
    // 1. Arrange
    double lower=-1,upper=-1;
    GeometryContainment side=GeometryContainment::Indeterminate;
    const Matrix4x4d identity=Matrix4x4d::identityMatrix();
    const Matrix4x4d shear=Matrix4x4d().translation(3,-2,1).multiply(
        Matrix4x4d::identityMatrix().withVal(0,0,2).withVal(0,1,0.5));
    const Vector3Dd seed(0.6,0.8,0),normal(0.3,0.65,0);
    const Vector3Dd point=shear.multiply(seed).add(normal.multiply(0.2/normal.length()));

    // Action
    const GeometryDistanceStatus status1 = AffineEllipsoidDistanceBounds::query(
        Vector3Dd(3,0,0),1,identity,Vector3Dd(1,0,0),side,lower,upper);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,status1);
    EXPECT_EQ(GeometryContainment::Outside,side);
    EXPECT_LE(lower,2); EXPECT_GE(upper,2);
    EXPECT_NEAR(2,lower,1e-12); EXPECT_NEAR(2,upper,1e-12);

    // Action
    const GeometryDistanceStatus status2 = AffineEllipsoidDistanceBounds::query(
        Vector3Dd(),1,identity,Vector3Dd(0,1,0),side,lower,upper);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,status2);
    EXPECT_EQ(GeometryContainment::Inside,side);
    EXPECT_GT(lower,0); EXPECT_LE(lower,1); EXPECT_GE(upper,1); EXPECT_NEAR(1,upper,1e-12);

    // Action
    const GeometryDistanceStatus status3 =
        AffineEllipsoidDistanceBounds::query(point,1,shear,seed,side,lower,upper);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, status3);
    EXPECT_EQ(GeometryContainment::Outside,side);
    EXPECT_LE(lower,0.2+1e-12); EXPECT_GE(upper,0.2-1e-12);
    EXPECT_NEAR(0.2,upper,1e-10);
}

TEST(AffineEllipsoidDistanceBoundsTest, InvalidUncertainAndRoundingModeKeepOutputs) {
    // 1. Arrange
    double lower=17,upper=23;
    GeometryContainment side=GeometryContainment::Boundary;
    SimpleBody body;
    Sphere sphere(1);
    body.setGeometryReference(&sphere);

    // Action
    const GeometryDistanceStatus status2 = AffineEllipsoidDistanceBounds::query(
        Vector3Dd(),1,Matrix4x4d().scale(0,1,1),Vector3Dd(1,0,0),side,lower,upper);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput,status2);

    // Action
    const Matrix4x4d ill=Matrix4x4d::identityMatrix().withVal(0,1,1).withVal(1,1,1e-18);
    const GeometryDistanceStatus status3 = AffineEllipsoidDistanceBounds::query(
        Vector3Dd(),1,Matrix4x4d(),Vector3Dd(),side,lower,upper);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput,status3);
    EXPECT_DOUBLE_EQ(17,lower); EXPECT_DOUBLE_EQ(23,upper);
    EXPECT_EQ(GeometryContainment::Boundary,side);

    // Action
    const GeometryDistanceStatus status=AffineEllipsoidDistanceBounds::query(
        Vector3Dd(2,0,0),1,ill,Vector3Dd(1,0,0),side,lower,upper);

    // Assert
    EXPECT_TRUE(status==GeometryDistanceStatus::Indeterminate || status==GeometryDistanceStatus::Valid);
    if (status==GeometryDistanceStatus::Indeterminate) { EXPECT_DOUBLE_EQ(17,lower); EXPECT_DOUBLE_EQ(23,upper); }
    if (status==GeometryDistanceStatus::Valid) {
        const double distance=2-java::Math::sqrt(2.0);
        EXPECT_LE(lower,distance+1e-12); EXPECT_GE(upper,distance-1e-12);
    }

    // Action
    lower=17; upper=23;
    side=GeometryContainment::Boundary;
    const int oldMode=fegetround();
    const int changed=fesetround(FE_DOWNWARD);
    const GeometryDistanceStatus unsupported=AffineEllipsoidDistanceBounds::query(
        Vector3Dd(3,0,0),1,Matrix4x4d(),Vector3Dd(1,0,0),side,lower,upper);
    const GeometryContainment unsupportedContainment=body.classifyPoint(Vector3Dd(3,0,0),0.1);
    const GeometryContainment unsupportedIntrinsic=sphere.classifyPoint(Vector3Dd(3,0,0),0.1);
    const int restored=fesetround(oldMode);

    // Assert
    EXPECT_EQ(0,changed); EXPECT_EQ(0,restored);
    EXPECT_EQ(GeometryDistanceStatus::Unsupported,unsupported);
    EXPECT_EQ(GeometryContainment::Unsupported,unsupportedContainment);
    EXPECT_EQ(GeometryContainment::Unsupported,unsupportedIntrinsic);
    EXPECT_DOUBLE_EQ(17,lower); EXPECT_DOUBLE_EQ(23,upper);
    EXPECT_EQ(GeometryContainment::Boundary,side);
}

TEST(AffineEllipsoidDistanceBoundsTest, SceneExposesCertifiedEnclosuresAndContainment) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setScale(Vector3Dd(3,2,1));
    GeometryContainment side=GeometryContainment::Indeterminate;
    double lower=0,upper=0;
    Box box(1,1,1);
    Cone cone(1,1,1);

    // Action
    const GeometryDistanceStatus status = body.encloseBoundaryDistance(
        Vector3Dd(3.2,0,0),Vector3Dd(1,0,0),side,lower,upper);
    const GeometryContainment containment1 = body.classifyPointCertified(Vector3Dd(),0.1);
    // World distance is 0.2; the plain inverse-norm bound is below 0.14.
    const GeometryContainment containment2 = body.classifyPointCertified(Vector3Dd(2.8,0,0),0.14);
    const GeometryContainment containment3 = body.classifyPointCertified(Vector3Dd(3.2,0,0),0.1);
    const GeometryContainment containment4 = body.classifyPointCertified(Vector3Dd(3.05,0,0),0.1);
    const GeometryContainment containment5 = body.classifyPointCertified(Vector3Dd(3.1,0,0),0.1);
    const GeometryContainment containment6 = body.classifyPointCertified(Vector3Dd(),-1);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,status);
    EXPECT_EQ(GeometryContainment::Outside,side);
    EXPECT_LE(lower,0.2+1e-14); EXPECT_GE(upper,0.2-1e-14);
    EXPECT_EQ(GeometryContainment::Inside,containment1);
    EXPECT_EQ(GeometryContainment::Inside,containment2);
    EXPECT_EQ(GeometryContainment::Outside,containment3);
    EXPECT_EQ(GeometryContainment::Boundary,containment4);
    EXPECT_EQ(GeometryContainment::Indeterminate,containment5);
    EXPECT_EQ(GeometryContainment::InvalidInput,containment6);

    // Action
    body.setGeometryReference(&box);
    const GeometryContainment containment7 = body.classifyPointCertified(Vector3Dd(),0.1);
    body.setGeometryReference(&cone);
    const GeometryContainment containment8 = body.classifyPointCertified(Vector3Dd(),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,containment7);
    EXPECT_EQ(GeometryContainment::Unsupported,containment8);
}

TEST(AffineEllipsoidDistanceBoundsTest, IndependentReferencesStayInsideCertifiedBounds) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1)
        .withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d inverseRotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,1)
        .withVal(1,0,-1).withVal(1,1,0);
    const Matrix4x4d shape=Matrix4x4d::identityMatrix().withVal(0,0,-2).withVal(0,1,0.5).withVal(1,2,-0.3);
    const Matrix4x4d inverseShape=Matrix4x4d::identityMatrix().withVal(0,0,-0.5)
        .withVal(0,1,0.25).withVal(0,2,0.075).withVal(1,2,0.3);
    const double samples[][4]={{0.12,0.27,0.31,0.484219147169112},
        {0.65,0.1,-0.2,0.437976391530554},{1.1,0.2,0.3,0.228896833955284},
        {0.1,-1.2,0.5,0.341598824284725},{-0.9,-0.4,-0.3,0.0336629761551959},
        {0,0,0,0.84234037196832}};
    const double factors[]={0.01,1,100};
    int definite=0;

    // Action / Assert
    for (int k=0;k<3;++k) {
        const double factor=factors[k];
        const Matrix4x4d forward=Matrix4x4d().translation(4,-3,2).multiply(rotation)
            .multiply(Matrix4x4d().scale(factor,factor,factor)).multiply(shape);
        const Matrix4x4d inverse=inverseShape.multiply(Matrix4x4d().scale(1/factor,1/factor,1/factor))
            .multiply(inverseRotation).multiply(Matrix4x4d().translation(-4,3,-2));
        ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
        for (int index=0;index<6;++index) {
            const Vector3Dd local(samples[index][0],samples[index][1],samples[index][2]);
            const Vector3Dd point=forward.multiply(local);
            const Vector3Dd seed=local.dotProduct(local)>0 ? local : Vector3Dd(1,0,0);
            GeometryContainment side=GeometryContainment::Indeterminate;
            double lower=0,upper=0;
            ASSERT_EQ(GeometryDistanceStatus::Valid,
                body.encloseBoundaryDistance(point,seed,side,lower,upper)) << k << ", " << index;
            const double reference=samples[index][3]*factor;
            EXPECT_LE(lower,reference+1e-9*factor) << k << ", " << index;
            EXPECT_GE(upper,reference-1e-9*factor) << k << ", " << index;
            const GeometryContainment expected=local.dotProduct(local)<1
                ? GeometryContainment::Inside : GeometryContainment::Outside;
            EXPECT_TRUE(side==expected || side==GeometryContainment::Indeterminate);
            const double nearTolerance=reference+1e-4*factor;
            const GeometryContainment near=body.classifyPointCertified(point,nearTolerance);
            EXPECT_TRUE(near==GeometryContainment::Boundary || near==GeometryContainment::Indeterminate);
            EXPECT_EQ(near,body.classifyPoint(point,nearTolerance));
            const double farTolerance=reference*0.25;
            const GeometryContainment far=body.classifyPointCertified(point,farTolerance);
            EXPECT_TRUE(far==expected || far==GeometryContainment::Indeterminate);
            EXPECT_EQ(far,body.classifyPoint(point,farTolerance));
            if (near==GeometryContainment::Boundary) ++definite;
            if (far==expected) ++definite;
        }
    }

    // Assert
    EXPECT_EQ(36,definite);
}

TEST(AffineEllipsoidDistanceBoundsTest, DiverseAffineFixturesEncloseIndependentDistances) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d matrices[]={
        Matrix4x4d::identityMatrix().withVal(0,1,0.9).withVal(0,2,0.2).withVal(1,2,0.6),
        Matrix4x4d::identityMatrix().withVal(0,0,0.2).withVal(1,1,3).withVal(1,2,0.4),
        Matrix4x4d::identityMatrix().withVal(0,1,0.8).withVal(0,2,0.4).withVal(1,0,0.3)
            .withVal(1,2,-0.2).withVal(2,0,0.1).withVal(2,1,0.5).withVal(2,2,1.2)
    };
    const Vector3Dd points[]={Vector3Dd(),Vector3Dd(0.1,0.3,-0.2),Vector3Dd(0.6,-0.2,0.1),
        Vector3Dd(0.3,0.6,0.2),Vector3Dd(1.2,0.3,-0.1),Vector3Dd(-0.4,-1.1,0.6),
        Vector3Dd(0.2,0.1,1.4),Vector3Dd(-0.9,0.3,-0.4)};
    // Generated independently by generate_certified_bounds_reference.py.
    const double expected[][8]={
        {0.578406438716408,0.436864249515077,0.21684579558424,0.342292911715945,
         0.222512940034161,0.318320672587438,0.453659506464624,0.0181298663812327},
        {0.2,0.166279867729029,0.0749031414139726,0.0947459615938375,
         0.0502305824969421,0.439324293232699,0.413291190037398,0.00675839616866524},
        {0.526534747238471,0.427659995509968,0.195778365340438,0.309070492537248,
         0.199911925624104,0.356476528572591,0.522022480951273,0.0172612127525319}
    };
    int verifiedSides=0,definite=0;

    // Action / Assert
    for (int matrix=0;matrix<3;++matrix) {
      ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(matrices[matrix],matrices[matrix].inverse()));
      for (int index=0;index<8;++index) {
        const Vector3Dd point=matrices[matrix].multiply(points[index]);
        const Vector3Dd seed=points[index].dotProduct(points[index])>0 ? points[index] : Vector3Dd(1,0,0);
        const GeometryContainment expectedSide=points[index].dotProduct(points[index])<1
            ? GeometryContainment::Inside : GeometryContainment::Outside;
        GeometryContainment side=GeometryContainment::Indeterminate;
        double lower=0,upper=0;
        ASSERT_EQ(GeometryDistanceStatus::Valid,AffineEllipsoidDistanceBounds::query(
            point,1,matrices[matrix],seed,side,lower,upper)) << matrix << ", " << index;
        EXPECT_LE(lower,expected[matrix][index]+1e-8) << matrix << ", " << index;
        EXPECT_GE(upper,expected[matrix][index]-1e-8) << matrix << ", " << index;
        EXPECT_TRUE(side==expectedSide || side==GeometryContainment::Indeterminate);
        if (side==expectedSide) ++verifiedSides;
        const GeometryContainment near=body.classifyPointCertified(point,expected[matrix][index]+1e-4);
        EXPECT_TRUE(near==GeometryContainment::Boundary || near==GeometryContainment::Indeterminate);
        if (near==GeometryContainment::Boundary) ++definite;
        const GeometryContainment far=body.classifyPointCertified(point,expected[matrix][index]*0.25);
        EXPECT_TRUE(far==expectedSide || far==GeometryContainment::Indeterminate);
        if (far==expectedSide) ++definite;
        GeometryContainment minimumSide=GeometryContainment::Indeterminate;
        double minimumLower=0,minimumUpper=0;
        ASSERT_EQ(GeometryDistanceStatus::Valid,body.encloseMinimumBoundaryDistance(
            point,1e-5,minimumSide,minimumLower,minimumUpper)) << matrix << ", " << index;
        EXPECT_LE(minimumLower,expected[matrix][index]+1e-8) << matrix << ", " << index;
        EXPECT_GE(minimumUpper,expected[matrix][index]-1e-8) << matrix << ", " << index;
        EXPECT_LE(minimumUpper-minimumLower,1e-5);
      }
    }

    // Assert
    EXPECT_GE(verifiedSides,20);
    EXPECT_EQ(48,definite);
}

TEST(AffineEllipsoidDistanceBoundsTest, NonUnitRadiusAndShearUseWorldTolerance) {
    // 1. Arrange
    Sphere sphere(2);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward=Matrix4x4d().translation(3,-2,1).multiply(
        Matrix4x4d::identityMatrix().withVal(0,0,2).withVal(0,1,0.5));
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,0,0.5).withVal(0,1,-0.25)
        .multiply(Matrix4x4d().translation(-3,2,-1));
    ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
    const Vector3Dd source(0.6,0.8,0),normal(0.3,0.65,0);
    const Vector3Dd point=forward.multiply(source.multiply(2)).add(normal.multiply(0.2/normal.length()));
    GeometryContainment side=GeometryContainment::Indeterminate;
    double lower=0,upper=0;

    // Action
    const GeometryDistanceStatus status =
        body.encloseBoundaryDistance(point,source,side,lower,upper);
    const GeometryContainment containment1 = body.classifyPointCertified(point,0.1);
    const GeometryContainment containment2 = body.classifyPointCertified(point,0.3);
    const GeometryContainment containment3 = body.classifyPointCertified(Vector3Dd(3,-2,1),0.1);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,status);
    EXPECT_EQ(GeometryContainment::Outside,side);
    EXPECT_LE(lower,0.2+1e-12); EXPECT_GE(upper,0.2-1e-12);
    EXPECT_EQ(GeometryContainment::Outside,containment1);
    EXPECT_EQ(GeometryContainment::Boundary,containment2);
    EXPECT_EQ(GeometryContainment::Inside,containment3);
}
