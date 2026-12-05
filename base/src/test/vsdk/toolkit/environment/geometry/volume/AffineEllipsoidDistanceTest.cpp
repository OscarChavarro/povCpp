#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistance.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/OrthogonalEllipsoidDistance.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(AffineEllipsoidDistanceTest, OrthogonalAxesCoverExteriorInteriorAndHardCase) {
    // 1. Arrange
    const Matrix4x4d forward=Matrix4x4d().translation(5,-2,3).multiply(Matrix4x4d().scale(-3,2,1));
    double distance=-1, error=-1;
    const Matrix4x4d shear=Matrix4x4d::identityMatrix().withVal(0,1,0.5);

    // Action
    const GeometryDistanceStatus status1 =
        OrthogonalEllipsoidDistance::query(Vector3Dd(5,-2,3),1,forward,distance,error);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, status1);
    EXPECT_NEAR(1,distance,1e-10);

    // Action
    const GeometryDistanceStatus status2 =
        OrthogonalEllipsoidDistance::query(Vector3Dd(1.8,-2,3),1,forward,distance,error);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, status2);
    EXPECT_NEAR(0.2,distance,1e-10);

    // Action
    const GeometryDistanceStatus status3 =
        OrthogonalEllipsoidDistance::query(Vector3Dd(4,-2,3),1,forward,distance,error);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, status3);
    EXPECT_NEAR(java::Math::sqrt(0.875),distance,1e-10);
    EXPECT_GT(error,0);

    // Action
    const GeometryDistanceStatus status4 =
        OrthogonalEllipsoidDistance::query(Vector3Dd(),1,shear,distance,error);
    const GeometryDistanceStatus status5 =
        OrthogonalEllipsoidDistance::query(Vector3Dd(),0,forward,distance,error);
    const GeometryDistanceStatus status6 =
        OrthogonalEllipsoidDistance::query(Vector3Dd(),1,Matrix4x4d().scale(1e-9,1,1),distance,error);
    // A nonzero column whose squared norm underflows is ill-conditioned,
    // not a proven singular input.
    distance=17;
    error=23;
    const GeometryDistanceStatus status7 =
        OrthogonalEllipsoidDistance::query(Vector3Dd(),1,Matrix4x4d().scale(1e-300,1,1),distance,error);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::Unsupported, status4);
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput, status5);
    EXPECT_EQ(GeometryDistanceStatus::Indeterminate, status6);
    EXPECT_EQ(GeometryDistanceStatus::Indeterminate, status7);
    EXPECT_DOUBLE_EQ(17,distance); EXPECT_DOUBLE_EQ(23,error);
}

TEST(AffineEllipsoidDistanceTest, ObliqueNormalOffsetsGiveWorldDistance) {
    // 1. Arrange
    const Matrix4x4d forward=Matrix4x4d().scale(3,2,1);
    const Vector3Dd surface(1.8,1.6,0);
    const Vector3Dd normal=Vector3Dd(1,2,0).multiply(1/java::Math::sqrt(5.0));
    double distance=0,error=0;

    // Action
    const GeometryDistanceStatus status1 =
        OrthogonalEllipsoidDistance::query(surface.add(normal.multiply(0.2)),1,forward,distance,error);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, status1);
    EXPECT_NEAR(0.2,distance,1e-9);

    // Action
    const GeometryDistanceStatus status2 =
        OrthogonalEllipsoidDistance::query(surface.subtract(normal.multiply(0.05)),1,forward,distance,error);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, status2);
    EXPECT_NEAR(0.05,distance,1e-9);
}

TEST(AffineEllipsoidDistanceTest, DistancesAgreeWithIndependentSurfaceSampling) {
    // 1. Arrange
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1)
        .withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d forward=Matrix4x4d().translation(4,-3,2).multiply(rotation)
        .multiply(Matrix4x4d().scale(-3,2,1));
    const Vector3Dd localPoints[]={Vector3Dd(),Vector3Dd(0.1,0.3,0.2),Vector3Dd(-0.7,0.1,0),
        Vector3Dd(0.6,0.7,0.1),Vector3Dd(1.4,0.3,0.5),Vector3Dd(-0.5,-1.2,0.3)};

    // Action / Assert
    for (int index=0;index<6;++index) {
        const Vector3Dd point=forward.multiply(localPoints[index]);
        double sampled=java::Double::MAX_VALUE;
        for (int latitude=0;latitude<=180;++latitude) {
            const double theta=java::Math::PI*latitude/180;
            for (int longitude=0;longitude<360;++longitude) {
                const double phi=2*java::Math::PI*longitude/360;
                const Vector3Dd unit(java::Math::sin(theta)*java::Math::cos(phi),
                    java::Math::sin(theta)*java::Math::sin(phi),java::Math::cos(theta));
                const double candidate=forward.multiply(unit).subtract(point).length();
                if (candidate<sampled) sampled=candidate;
            }
        }
        double distance=0,error=0;
        ASSERT_EQ(GeometryDistanceStatus::Valid,
            OrthogonalEllipsoidDistance::query(point,1,forward,distance,error));
        // The Frobenius norm is below 3.75; the two angular half-steps
        // sum to pi/180, so 0.07 bounds the surface sampling error.
        EXPECT_LE(distance,sampled+error);
        EXPECT_GE(distance,sampled-0.07-error);
    }
}

TEST(AffineEllipsoidDistanceTest, RepeatedAxesRotationRadiusAndFailureAreExplicit) {
    // 1. Arrange
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1)
        .withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d forward=Matrix4x4d().translation(4,2,-3).multiply(rotation)
        .multiply(Matrix4x4d().scale(-2,2,1));
    double distance=-1,error=-1;
    const Vector3Dd endpoint=forward.multiply(Vector3Dd(2,0,0));

    // Action
    const GeometryDistanceStatus status1 =
        OrthogonalEllipsoidDistance::query(Vector3Dd(4,2,-3),2,forward,distance,error);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, status1);
    EXPECT_NEAR(2,distance,1e-10);

    // Action
    const GeometryDistanceStatus status2 =
        OrthogonalEllipsoidDistance::query(endpoint,2,forward,distance,error);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, status2);
    EXPECT_NEAR(0,distance,1e-10);

    // Action
    error=23;
    distance=17;
    const GeometryDistanceStatus status3 = OrthogonalEllipsoidDistance::query(Vector3Dd(),2,
            Matrix4x4d::identityMatrix().withVal(0,1,0.3),distance,error);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::Unsupported, status3);
    EXPECT_DOUBLE_EQ(17,distance);
    EXPECT_DOUBLE_EQ(23,error);

    // Action
    const GeometryDistanceStatus status4 =
        OrthogonalEllipsoidDistance::query(Vector3Dd(java::Double::NaN,0,0),2,forward,distance,error);
    const GeometryDistanceStatus status5 =
        OrthogonalEllipsoidDistance::query(Vector3Dd(),2,Matrix4x4d().scale(0,1,1),distance,error);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput, status4);
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput, status5);
    EXPECT_DOUBLE_EQ(17,distance);
    EXPECT_DOUBLE_EQ(23,error);
}

TEST(AffineEllipsoidDistanceTest, ShearSupportsExactNormalOffsetsAndCenter) {
    // 1. Arrange
    const Matrix4x4d forward=Matrix4x4d().translation(3,-2,1).multiply(
        Matrix4x4d::identityMatrix().withVal(0,0,2).withVal(0,1,0.5));
    const Vector3Dd surface=forward.multiply(Vector3Dd(0.6,0.8,0));
    const Vector3Dd n(0.3,0.65,0);
    const Vector3Dd normal=n.multiply(1/n.length());
    double distance=0,error=0;
    Vector3Dd witness;

    // Action
    const GeometryDistanceStatus status1 =
        AffineEllipsoidDistance::query(surface.add(normal.multiply(0.2)),1,forward,distance,error);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, status1);
    EXPECT_NEAR(0.2,distance,1e-9);

    // Action
    const GeometryDistanceStatus status2 =
        AffineEllipsoidDistance::query(surface.subtract(normal.multiply(0.05)),1,forward,distance,error);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, status2);
    EXPECT_NEAR(0.05,distance,1e-9);

    // Action
    const GeometryDistanceStatus status3 =
        AffineEllipsoidDistance::query(Vector3Dd(3,-2,1),1,forward,distance,error);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid, status3);
    EXPECT_NEAR(java::Math::sqrt((5.25-java::Math::sqrt(11.5625))/2),distance,1e-9);

    // Action
    const GeometryDistanceStatus status4 = AffineEllipsoidDistance::queryWithWitness(
        surface.add(normal.multiply(0.2)),1,forward,distance,error,witness);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,status4);
    EXPECT_NEAR(0,witness.subtract(surface).length(),1e-9);
}

TEST(AffineEllipsoidDistanceTest, ShearedNearSingularityDoesNotInventDistance) {
    // 1. Arrange
    const Matrix4x4d forward=Matrix4x4d::identityMatrix().withVal(0,1,1).withVal(1,1,1e-8);
    double distance=17,error=23;

    // Action
    const GeometryDistanceStatus status =
        AffineEllipsoidDistance::query(Vector3Dd(),1,forward,distance,error);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::Indeterminate, status);
    EXPECT_DOUBLE_EQ(17,distance);
    EXPECT_DOUBLE_EQ(23,error);
}

TEST(AffineEllipsoidDistanceTest, SceneBodyExposesAffineDistanceAndFailures) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward=Matrix4x4d().translation(3,-2,1).multiply(
        Matrix4x4d::identityMatrix().withVal(0,0,2).withVal(0,1,0.5));
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,0,0.5).withVal(0,1,-0.25)
        .multiply(Matrix4x4d().translation(-3,2,-1));
    ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
    const Vector3Dd n(0.3,0.65,0);
    const Vector3Dd point=forward.multiply(Vector3Dd(0.6,0.8,0)).add(n.multiply(0.2/n.length()));
    double distance=0,error=0;
    Box box(1,1,1);

    // Action
    const GeometryDistanceStatus status1 = body.estimateBoundaryDistance(point,distance,error);

    // Assert
    ASSERT_EQ(GeometryDistanceStatus::Valid,status1);
    EXPECT_NEAR(0.2,distance,1e-9);
    EXPECT_GT(error,0);

    // Action
    body.setGeometryReference(&box);
    distance=17; error=23;
    const GeometryDistanceStatus status2 = body.estimateBoundaryDistance(point,distance,error);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::Unsupported,status2);
    EXPECT_DOUBLE_EQ(17,distance); EXPECT_DOUBLE_EQ(23,error);

    // Action
    const GeometryDistanceStatus status3 =
        body.estimateBoundaryDistance(Vector3Dd(java::Double::NaN,0,0),distance,error);
    body.setGeometryReference(&sphere);
    body.resetAffinePlacement();
    body.setScale(Vector3Dd(0,1,1));
    const GeometryDistanceStatus status4 = body.estimateBoundaryDistance(point,distance,error);
    body.setScale(Vector3Dd(1e-12,1,1));
    const GeometryDistanceStatus status5 = body.estimateBoundaryDistance(point,distance,error);

    // Assert
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput, status3);
    EXPECT_EQ(GeometryDistanceStatus::InvalidInput,status4);
    EXPECT_EQ(GeometryDistanceStatus::Indeterminate,status5);
    EXPECT_DOUBLE_EQ(17,distance); EXPECT_DOUBLE_EQ(23,error);
}

TEST(AffineEllipsoidDistanceTest, ShearedDistanceAgreesWithIndependentSurfaceSampling) {
    // 1. Arrange
    const Matrix4x4d forward=Matrix4x4d().translation(1,-3,2).multiply(
        Matrix4x4d::identityMatrix().withVal(0,0,-2).withVal(0,1,0.5).withVal(1,2,-0.3));
    const Vector3Dd samples[]={Vector3Dd(),Vector3Dd(0.1,0.3,0.2),Vector3Dd(-0.7,0.1,0),
        Vector3Dd(0.6,0.7,0.1),Vector3Dd(1.4,0.3,0.5),Vector3Dd(-0.5,-1.2,0.3)};

    // Action / Assert
    for (int index=0;index<6;++index) {
        const Vector3Dd point=forward.multiply(samples[index]);
        double sampled=java::Double::MAX_VALUE;
        for (int latitude=0;latitude<=180;++latitude) {
            const double theta=java::Math::PI*latitude/180;
            for (int longitude=0;longitude<360;++longitude) {
                const double phi=2*java::Math::PI*longitude/360;
                const Vector3Dd unit(java::Math::sin(theta)*java::Math::cos(phi),
                    java::Math::sin(theta)*java::Math::sin(phi),java::Math::cos(theta));
                const double candidate=forward.multiply(unit).subtract(point).length();
                if (candidate<sampled) sampled=candidate;
            }
        }
        double distance=0,error=0;
        ASSERT_EQ(GeometryDistanceStatus::Valid,
            AffineEllipsoidDistance::query(point,1,forward,distance,error));
        // ||A||_F < 2.6 and the sum of angular half-steps is pi/180.
        EXPECT_LE(distance,sampled+error);
        EXPECT_GE(distance,sampled-0.05-error);
    }
}

TEST(AffineEllipsoidDistanceTest, ShearedDistanceMatchesIndependentConstrainedMinimization) {
    // 1. Arrange
    const Matrix4x4d forward=Matrix4x4d::identityMatrix().withVal(0,0,-2)
        .withVal(0,1,0.5).withVal(1,2,-0.3);
    // Generated by generate_ellipsoid_distance_reference.py: independent
    // constrained SLSQP with eight surface seeds, keeping the smallest value.
    const double samples[][4]={
        {0.12,0.27,0.31,0.484219147169112},{0.65,0.1,-0.2,0.437976391530554},
        {0.21,-0.72,0.35,0.200937270429387},{0.35,0.55,0.15,0.293307568130137},
        {1.1,0.2,0.3,0.228896833955284},{-1.1,0.8,0.4,0.717026711154501},
        {0.1,-1.2,0.5,0.341598824284725},{0.3,0.2,1.5,0.529526975338513},
        {-0.9,-0.4,-0.3,0.0336629761551959},{0.01,0.01,0.01,0.828855732290258},
        {0,0,0,0.84234037196832},{1.5,-1.4,0.9,2.19701576003708}
    };

    // Action / Assert
    for (int i=0;i<12;++i) {
        const Vector3Dd point=forward.multiply(Vector3Dd(samples[i][0],samples[i][1],samples[i][2]));
        double distance=0,error=0;
        ASSERT_EQ(GeometryDistanceStatus::Valid,
            AffineEllipsoidDistance::query(point,1,forward,distance,error)) << i;
        EXPECT_NEAR(samples[i][3],distance,5e-7) << i;
        EXPECT_LE(java::Math::abs(samples[i][3]-distance),error+5e-12) << i;
    }
}

TEST(AffineEllipsoidDistanceTest, NumericalReferenceSurvivesRotationTranslationAndScale) {
    // 1. Arrange
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1)
        .withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d shape=Matrix4x4d::identityMatrix().withVal(0,0,-2)
        .withVal(0,1,0.5).withVal(1,2,-0.3);
    const double samples[][4]={{0.12,0.27,0.31,0.484219147169112},
        {0.1,-1.2,0.5,0.341598824284725},{0.01,0.01,0.01,0.828855732290258},
        {-0.9,-0.4,-0.3,0.0336629761551959}};
    const double factors[]={0.01,1,100};

    // Action / Assert
    for (int k=0;k<3;++k) {
        const double factor=factors[k];
        const Matrix4x4d forward=Matrix4x4d().translation(4,-3,2).multiply(rotation)
            .multiply(Matrix4x4d().scale(factor,factor,factor)).multiply(shape);
        for (int i=0;i<4;++i) {
            const Vector3Dd point=forward.multiply(Vector3Dd(samples[i][0],samples[i][1],samples[i][2]));
            double distance=0,error=0;
            ASSERT_EQ(GeometryDistanceStatus::Valid,
                AffineEllipsoidDistance::query(point,1,forward,distance,error)) << k << ", " << i;
            EXPECT_NEAR(samples[i][3]*factor,distance,5e-7*factor) << k << ", " << i;
        }
    }
}
