#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayWorkspace.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSegmentClassification.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

static const Ray alongX = Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));

TEST(CsgRayWorkspaceTest, ReusedStorageGivesFreshResults) {
    // 1. Arrange
    SimpleBody outer, hole, side;
    outer.setGeometry(new Sphere(2)); hole.setGeometry(new Sphere(1));
    side.setGeometry(new Box(1,1,1));
    side.setPosition(Vector3Dd(1.5,0,0));
    CsgBodyOperand a(outer), b(hole), c(side);
    CsgTree shell(CsgOperation::DIFFERENCE), small(CsgOperation::UNION);
    ASSERT_TRUE(shell.addOperand(a)); ASSERT_TRUE(shell.addOperand(b));
    ASSERT_TRUE(shell.addOperand(c));
    ASSERT_TRUE(small.addOperand(b));
    CsgRayWorkspace workspace;
    CsgRayClassification reused;
    const CsgTree* order[5]={&shell,&small,&shell,&small,&shell};
    CsgTestOperand uncertain(GeometryContainment::Indeterminate);
    CsgTree failing(CsgOperation::UNION);
    ASSERT_TRUE(failing.addOperand(a)); ASSERT_TRUE(failing.addOperand(uncertain));

    // Action / Assert
    for (int i=0;i<5;++i) {
        CsgRayClassification fresh;
        const Ray ray=Ray::fromAffine(Vector3Dd(-5,0.1*i,0),Vector3Dd(1,0,0));
        ASSERT_EQ(RaySolidQueryStatus::Supported,
            CsgRothRayClassifier::classify(*order[i],ray,RayCrossingQuery(0,20),fresh));
        ASSERT_EQ(RaySolidQueryStatus::Supported,
            CsgRothRayClassifier::classify(*order[i],ray,RayCrossingQuery(0,20),workspace,reused));
        ASSERT_EQ(fresh.getSolid().boundaries.size(),reused.getSolid().boundaries.size());
        ASSERT_EQ(fresh.getSolid().insideSegments.size(),reused.getSolid().insideSegments.size());
        ASSERT_EQ(fresh.getLeaves().size(),reused.getLeaves().size());
        for (long int k=0;k<fresh.getSolid().boundaries.size();++k) {
            EXPECT_EQ(fresh.getSolid().boundaries.get(k).t,reused.getSolid().boundaries.get(k).t);
            EXPECT_EQ(fresh.getSolid().boundaries.get(k).normalReversed,reused.getSolid().boundaries.get(k).normalReversed);
            EXPECT_EQ(fresh.getSolid().boundaries.get(k).getInstanceCount(),reused.getSolid().boundaries.get(k).getInstanceCount());
            ASSERT_EQ(fresh.getOwnerCount(k),reused.getOwnerCount(k));
            EXPECT_EQ(fresh.getOwner(k,0)->leafIndex,reused.getOwner(k,0)->leafIndex);
        }
        for (long int k=0;k<fresh.getLeaves().size();++k)
            EXPECT_EQ(fresh.getLeaves().get(k)->getPath().getLength(),reused.getLeaves().get(k)->getPath().getLength());
    }

    // Action
    const RaySolidQueryStatus status =
        CsgRothRayClassifier::classify(failing,alongX,RayCrossingQuery(0,20),workspace,reused);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Unsupported, status);
    EXPECT_EQ(0,reused.getLeaves().size());
    EXPECT_EQ(0,reused.getSolid().insideSegments.size());
    EXPECT_FALSE(reused.getVersions().isCaptured());
}
