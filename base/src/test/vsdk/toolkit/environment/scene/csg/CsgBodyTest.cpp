#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSegmentClassification.txx"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"

TEST(CsgBodyTest, DifferenceHitsCarryLeafNormalsMaterialsAndPlacement) {
    // 1. Arrange
    CsgBody body(CsgOperation::DIFFERENCE,CsgBodyEvaluator::ROTH);
    SimpleBody* outer=new SimpleBody(); outer->setGeometry(new Sphere(2));
    outer->setMaterial(new SimpleMaterial());
    SimpleBody* hole=new SimpleBody(); hole->setGeometry(new Sphere(1));
    hole->setMaterial(new SimpleMaterial());
    hole->setPosition(Vector3Dd(1.5,0,0));
    ASSERT_TRUE(body.addLeaf(0,outer)); ASSERT_TRUE(body.addLeaf(0,hole));
    RayHit hit(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL,false);
    GeometryBounds bounds;
    RaySolidClassification solid;

    // Action
    const bool leafAdded = body.addLeaf(3,new SimpleBody());
    const long nodeIndex = body.addNode(5,CsgOperation::UNION);

    // Assert
    EXPECT_FALSE(leafAdded);
    EXPECT_EQ(-1,nodeIndex);
    ASSERT_EQ(2,body.getLeafCount());

    // Action
    const bool intersects1 =
        body.doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(-5,0,0),Vector3Dd(1,0,0)),&hit);

    // Assert
    ASSERT_TRUE(intersects1);
    EXPECT_NEAR(3,hit.getHitDistance(),1e-12);
    EXPECT_NEAR(-1,hit.normal.x(),1e-12); EXPECT_NEAR(-2,hit.point.x(),1e-12);
    EXPECT_EQ(outer->getMaterial(),hit.material);

    // Action
    hit.reset(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL);
    const bool intersects2 =
        body.doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(5,0,0),Vector3Dd(-1,0,0)),&hit);

    // Assert
    ASSERT_TRUE(intersects2);
    EXPECT_NEAR(4.5,hit.getHitDistance(),1e-12);
    EXPECT_NEAR(1,hit.normal.x(),1e-12);
    EXPECT_EQ(hole->getMaterial(),hit.material);

    // Action
    body.setPosition(Vector3Dd(0,0,10));
    body.getWorldBounds(bounds);
    const bool intersects3 =
        body.doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(-5,0,0),Vector3Dd(1,0,0)),&hit);
    hit.reset(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL);
    const bool intersects4 =
        body.doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(-5,0,10),Vector3Dd(1,0,0)),&hit);
    const GeometryContainment containment1 = body.classifyPointCertified(Vector3Dd(-1,0,10),1e-9);
    const GeometryContainment containment2 = body.classifyPointCertified(Vector3Dd(1.5,0,10),1e-9);
    const RaySolidQueryStatus status =
        body.classifyRay(Ray::fromAffine(Vector3Dd(-5,0,10),Vector3Dd(1,0,0)),RayCrossingQuery(0,20),solid);

    // Assert
    EXPECT_FALSE(intersects3);
    ASSERT_TRUE(intersects4);
    EXPECT_NEAR(3,hit.getHitDistance(),1e-12); EXPECT_NEAR(10,hit.point.z(),1e-12);
    ASSERT_EQ(GeometryBounds::Kind::Finite,bounds.getKind());
    EXPECT_LE(bounds.getMinimum().z(),8); EXPECT_GE(bounds.getMaximum().z(),12);
    EXPECT_EQ(GeometryContainment::Inside,containment1);
    EXPECT_EQ(GeometryContainment::Outside,containment2);
    ASSERT_EQ(RaySolidQueryStatus::Supported, status);
    ASSERT_EQ(2,solid.boundaries.size());
    EXPECT_NEAR(3,solid.boundaries.get(0).t,1e-12);
    EXPECT_NEAR(5.5,solid.boundaries.get(1).t,1e-12);
}

TEST(CsgBodyTest, EvaluatorsDifferOnNestedUnionInternalSurfaces) {
    // 1. Arrange
    CsgBody* bodies[2]={new CsgBody(CsgOperation::DIFFERENCE,CsgBodyEvaluator::ROTH),
        new CsgBody(CsgOperation::DIFFERENCE,CsgBodyEvaluator::CROSSING_MEMBERSHIP)};
    RayHit roth(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL,false), pov(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL,false);
    const Ray fromHole=Ray::fromAffine(Vector3Dd(0,0,0),Vector3Dd(1,0,0));

    // Action / Assert
    for (int i=0;i<2;++i) {
        SimpleBody* outer=new SimpleBody(); outer->setGeometry(new Sphere(5));
        SimpleBody* left=new SimpleBody(); left->setGeometry(new Sphere(2)); left->setPosition(Vector3Dd(-1,0,0));
        SimpleBody* right=new SimpleBody(); right->setGeometry(new Sphere(2)); right->setPosition(Vector3Dd(1,0,0));
        ASSERT_TRUE(bodies[i]->addLeaf(0,outer));
        const long int holes=bodies[i]->addNode(0,CsgOperation::UNION);
        ASSERT_EQ(1,holes);
        ASSERT_TRUE(bodies[i]->addLeaf(holes,left)); ASSERT_TRUE(bodies[i]->addLeaf(holes,right));
        RayHit outside(RayHit::DETAIL_NONE,false);
        ASSERT_TRUE(bodies[i]->doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(-10,0,0),Vector3Dd(1,0,0)),&outside));
        EXPECT_NEAR(5,outside.getHitDistance(),1e-12);
    }

    // Action
    const bool intersects1 = bodies[0]->doIntersectionFirstHit(fromHole,&roth);
    const bool intersects2 = bodies[1]->doIntersectionFirstHit(fromHole,&pov);

    // Assert
    ASSERT_TRUE(intersects1);
    ASSERT_TRUE(intersects2);
    EXPECT_NEAR(3,roth.getHitDistance(),1e-12);
    EXPECT_NEAR(1,pov.getHitDistance(),1e-12);
    EXPECT_NEAR(-1,roth.normal.x(),1e-12);
    EXPECT_NEAR(-1,pov.normal.x(),1e-12);
    delete bodies[0]; delete bodies[1];
}
