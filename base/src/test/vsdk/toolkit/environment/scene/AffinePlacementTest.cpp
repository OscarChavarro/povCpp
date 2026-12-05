#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacement.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"

TEST(AffinePlacementTest, ValidatesPairsAndRejectsInvalidOrInconsistentMatrices) {
    // 1. Arrange
    const Matrix4x4d forward=Matrix4x4d().translation(3,-2,1).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,0.5));
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,1,-0.5).multiply(
        Matrix4x4d().translation(-3,2,-1));

    // Action
    const AffinePlacementStatus status1 = AffinePlacement::validate(forward,inverse);
    const AffinePlacementStatus status2 = AffinePlacement::validate(
        Matrix4x4d().scale(0,1,1),Matrix4x4d());
    const AffinePlacementStatus status3 = AffinePlacement::validate(forward,Matrix4x4d());
    const AffinePlacementStatus status4 = AffinePlacement::validate(
        Matrix4x4d().scale(1e-200,1e-200,1),Matrix4x4d().scale(1e200,1e200,1));
    const AffinePlacementStatus status5 = AffinePlacement::validate(
        forward.withVal(3,0,1),inverse);
    const AffinePlacementStatus status6 = AffinePlacement::validate(
        forward.withVal(0,0,java::Double::POSITIVE_INFINITY),inverse);

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Valid,status1);
    EXPECT_EQ(AffinePlacementStatus::Invalid,status2);
    EXPECT_EQ(AffinePlacementStatus::Indeterminate,status3);
    EXPECT_EQ(AffinePlacementStatus::Indeterminate,status4);
    EXPECT_EQ(AffinePlacementStatus::Invalid,status5);
    EXPECT_EQ(AffinePlacementStatus::Invalid,status6);
}

TEST(AffinePlacementTest, SceneCrossingsKeepParametersAndInstanceProvenance) {
    // 1. Arrange
    SimpleBody body;
    Sphere* sphere=new Sphere(1);
    body.setGeometry(sphere);
    body.setPosition(Vector3Dd(3,0,0));
    body.setScale(Vector3Dd(-2,1,1));
    const Ray ray=Ray::fromAffine(Vector3Dd(-1,0,0),Vector3Dd(2,0,0));
    RayCrossingTestCollector result;

    // Action
    const RayCrossingSupport support = body.emitRayCrossings(ray,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported,support);
    ASSERT_EQ(2,result.roots.size());
    EXPECT_DOUBLE_EQ(1,result.roots.get(0)); EXPECT_DOUBLE_EQ(3,result.roots.get(1));
    EXPECT_EQ(sphere,result.geometries.get(0)); EXPECT_EQ(1,result.instanceCounts.get(0));
    EXPECT_EQ(RayCrossingKind::Entering,result.kinds.get(0));
    EXPECT_EQ(RayCrossingKind::Leaving,result.kinds.get(1));
}

TEST(AffinePlacementTest, ExplicitShearDrivesQueriesRenderingAndEditing) {
    // 1. Arrange
    SimpleBody body;
    Sphere* sphere=new Sphere(1);
    body.setGeometry(sphere);
    const Matrix4x4d forward=Matrix4x4d().translation(3,0,0).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,0.5)).multiply(Matrix4x4d().scale(2,1,1));
    const Matrix4x4d inverse=Matrix4x4d().scale(0.5,1,1).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,-0.5)).multiply(Matrix4x4d().translation(-3,0,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
    const Ray ray=Ray::fromAffine(forward.multiply(Vector3Dd(-3,0,0)),
        forward.withoutTranslation().multiply(Vector3Dd(1,0,0)));
    RaySolidClassification classification;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, true);
    const Matrix4x4d before=body.getAffinePlacement();
    Matrix4x4d moved, movedInverse;

    // Action
    const bool decomposedPlacementSupported1 = body.supportsDecomposedPlacement();
    const RaySolidQueryStatus status1 = body.classifyRay(ray,RayCrossingQuery(0,10),classification);
    const bool intersects = body.doIntersectionFirstHit(ray,&hit);
    const GeometryContainment containment1 = body.classifyPoint(forward.multiply(Vector3Dd()),0);
    const GeometryContainment containment2 = body.classifyPoint(forward.multiply(Vector3Dd()),0.1);

    // Assert
    EXPECT_FALSE(decomposedPlacementSupported1);
    ASSERT_EQ(RaySolidQueryStatus::Supported,status1);
    ASSERT_EQ(2,classification.boundaries.size());
    EXPECT_NEAR(2,classification.boundaries.get(0).t,1e-12);
    ASSERT_TRUE(intersects);
    ASSERT_NE(nullptr,hit.getRay()); EXPECT_NEAR(2,hit.getRay()->getT(),1e-12);
    EXPECT_NEAR(1,hit.point.x(),1e-12);
    EXPECT_NEAR(-0.8944271909999159,hit.normal.x(),1e-12);
    EXPECT_NEAR(0.4472135954999579,hit.normal.y(),1e-12);
    EXPECT_EQ(GeometryContainment::Inside,containment1);
    EXPECT_EQ(GeometryContainment::Inside,containment2);

    // Action
    const AffinePlacementStatus status2 =
        body.setAffinePlacement(Matrix4x4d().scale(0,1,1),Matrix4x4d());

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Invalid,status2);
    EXPECT_TRUE(body.getAffinePlacement().epsilonEquals(before,0));

    // Action
    body.setPosition(Vector3Dd(5,1,0));
    const AffinePlacementStatus status3 = body.queryAffinePlacement(moved,movedInverse);
    body.resetAffinePlacement();
    const bool decomposedPlacementSupported2 = body.supportsDecomposedPlacement();

    // Assert
    ASSERT_EQ(AffinePlacementStatus::Valid,status3);
    EXPECT_NEAR(5,moved.multiply(Vector3Dd()).x(),1e-12);
    EXPECT_NEAR(0,movedInverse.multiply(Vector3Dd(5,1,0)).length(),1e-12);
    EXPECT_TRUE(decomposedPlacementSupported2);
    EXPECT_TRUE(body.getAffinePlacement().epsilonEquals(Matrix4x4d(),0));
}
