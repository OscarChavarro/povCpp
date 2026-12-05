#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafQuery.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgRayLeafQueryTest, CollectsPlacedDifferenceAndPreservesOrientation) {
    // 1. Arrange
    SimpleBody outer, inner;
    outer.setGeometry(new Sphere(2)); inner.setGeometry(new Sphere(1));
    CsgBodyOperand a(outer), b(inner);
    CsgTree difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(difference.addOperand(a)); ASSERT_TRUE(difference.addOperand(b));
    CsgPlacedExpression placed(difference);
    const Matrix4x4d forward=Matrix4x4d().translation(3,0,0).multiply(Matrix4x4d().scale(2,1,1));
    const Matrix4x4d inverse=Matrix4x4d().scale(0.5,1,1).multiply(Matrix4x4d().translation(-3,0,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(forward,inverse));
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(placed));
    CsgRayLeafBatch batch;

    // Action
    const RaySolidQueryStatus status = CsgRayLeafQuery::query(root,
        Ray::fromAffine(Vector3Dd(-5,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(0,20),batch);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,status);
    ASSERT_EQ(2,batch.size());

    // Action
    const CsgRayLeaf* first=batch.get(0);
    const CsgRayLeaf* second=batch.get(1);

    // Assert
    ASSERT_EQ(2,first->getPath().getLength()); ASSERT_EQ(2,second->getPath().getLength());
    EXPECT_EQ(&placed,first->getPath().getOperand(0)); EXPECT_EQ(&a,first->getPath().getOperand(1));
    EXPECT_EQ(&b,second->getPath().getOperand(1));
    EXPECT_FALSE(first->getPath().isReversed()); EXPECT_TRUE(second->getPath().isReversed());
    const RaySolidClassification& out=first->getClassification();
    const RaySolidClassification& in=second->getClassification();
    ASSERT_EQ(2,out.boundaries.size()); ASSERT_EQ(2,in.boundaries.size());
    ASSERT_EQ(3,out.insideSegments.size()); ASSERT_EQ(3,in.insideSegments.size());
    EXPECT_DOUBLE_EQ(4,out.boundaries.get(0).t); EXPECT_DOUBLE_EQ(12,out.boundaries.get(1).t);
    EXPECT_DOUBLE_EQ(6,in.boundaries.get(0).t); EXPECT_DOUBLE_EQ(10,in.boundaries.get(1).t);
    EXPECT_FALSE(out.insideSegments.get(0)); EXPECT_TRUE(out.insideSegments.get(1));
    EXPECT_FALSE(out.insideSegments.get(2));
    EXPECT_FALSE(in.insideSegments.get(0)); EXPECT_TRUE(in.insideSegments.get(1));
    EXPECT_FALSE(in.insideSegments.get(2));
    EXPECT_FALSE(out.boundaries.get(0).normalReversed);
    EXPECT_TRUE(in.boundaries.get(0).normalReversed);
    ASSERT_EQ(1,out.boundaries.get(0).getInstanceCount());
    ASSERT_EQ(1,first->getPlacementCount());
    const CsgRayPlacement* parent=first->getPlacement(0);
    ASSERT_NE(nullptr,parent);
    EXPECT_EQ(&placed,parent->operand);
    EXPECT_DOUBLE_EQ(3,parent->childToParent.multiply(Vector3Dd()).x());
}

TEST(CsgRayLeafQueryTest, KeepsCoincidentLeavesAndClearsResultsOnFailure) {
    // 1. Arrange
    SimpleBody sphere; sphere.setGeometry(new Sphere(1));
    CsgBodyOperand a(sphere), alias(sphere);
    CsgTree equal(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(equal.addOperand(a)); ASSERT_TRUE(equal.addOperand(alias));
    CsgRayLeafBatch batch;
    const Ray ray=Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));
    CsgTestOperand unsupported(GeometryContainment::Indeterminate);
    CsgTree partial(CsgOperation::UNION);
    ASSERT_TRUE(partial.addOperand(a)); ASSERT_TRUE(partial.addOperand(unsupported));

    // Action
    const RaySolidQueryStatus status1 =
        CsgRayLeafQuery::query(equal,ray,RayCrossingQuery(0,10),batch);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,status1);
    ASSERT_EQ(2,batch.size());
    EXPECT_DOUBLE_EQ(batch.get(0)->getClassification().boundaries.get(0).t,batch.get(1)->getClassification().boundaries.get(0).t);
    EXPECT_FALSE(batch.get(0)->getPath().isReversed());
    EXPECT_TRUE(batch.get(1)->getPath().isReversed());

    // Action
    const RaySolidQueryStatus status2 =
        CsgRayLeafQuery::query(partial,ray,RayCrossingQuery(0,10),batch);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Unsupported,status2);
    EXPECT_EQ(0,batch.size());

    // Action
    unsupported.setMalformedRay(true);
    const RaySolidQueryStatus status3 =
        CsgRayLeafQuery::query(partial,ray,RayCrossingQuery(0,10),batch);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate,status3);
    EXPECT_EQ(0,batch.size());

    // Action
    const RaySolidQueryStatus status4 =
        CsgRayLeafQuery::query(equal,ray,RayCrossingQuery(1,1),batch);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput,status4);
    EXPECT_EQ(0,batch.size());
}

TEST(CsgRayLeafQueryTest, NestedDifferencesPreserveParityAndLeafParameter) {
    // 1. Arrange
    SimpleBody outer, middle, inner;
    outer.setGeometry(new Sphere(3)); middle.setGeometry(new Sphere(2));
    inner.setGeometry(new Sphere(1));
    CsgBodyOperand a(outer), b(middle), c(inner);
    CsgTree nested(CsgOperation::DIFFERENCE), root(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(nested.addOperand(b)); ASSERT_TRUE(nested.addOperand(c));
    ASSERT_TRUE(root.addOperand(a)); ASSERT_TRUE(root.addOperand(nested));
    CsgRayLeafBatch batch;

    // Action
    const RaySolidQueryStatus status = CsgRayLeafQuery::query(root,
        Ray::fromAffine(Vector3Dd(-5,0,0),Vector3Dd(2,0,0)),RayCrossingQuery(0,10),batch);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,status);
    ASSERT_EQ(3,batch.size());
    EXPECT_FALSE(batch.get(0)->getPath().isReversed());
    EXPECT_TRUE(batch.get(1)->getPath().isReversed());
    EXPECT_FALSE(batch.get(2)->getPath().isReversed());
    EXPECT_TRUE(batch.get(1)->getClassification().boundaries.get(0).normalReversed);
    EXPECT_FALSE(batch.get(2)->getClassification().boundaries.get(0).normalReversed);
    EXPECT_DOUBLE_EQ(1,batch.get(0)->getClassification().boundaries.get(0).t);
    EXPECT_DOUBLE_EQ(1.5,batch.get(1)->getClassification().boundaries.get(0).t);
    EXPECT_DOUBLE_EQ(2,batch.get(2)->getClassification().boundaries.get(0).t);
}

TEST(CsgRayLeafQueryTest, CollectsBasicSolidFamiliesAndEndpointEvents) {
    // 1. Arrange
    SimpleBody box, halfspace, quadric;
    box.setGeometry(new Box(2,2,2));
    halfspace.setGeometry(new PlanarHalfSpace(1,0,0,0));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1));
    CsgBodyOperand a(box), b(halfspace), c(quadric);
    CsgTree root(CsgOperation::INTERSECTION);
    ASSERT_TRUE(root.addOperand(a)); ASSERT_TRUE(root.addOperand(b));
    ASSERT_TRUE(root.addOperand(c));
    CsgRayLeafBatch batch;

    // Action
    const RaySolidQueryStatus status = CsgRayLeafQuery::query(root,
        Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(2,4),batch);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,status);
    ASSERT_EQ(3,batch.size());
    ASSERT_EQ(2,batch.get(0)->getClassification().boundaries.size());
    ASSERT_EQ(1,batch.get(1)->getClassification().boundaries.size());
    ASSERT_EQ(2,batch.get(2)->getClassification().boundaries.size());
    EXPECT_DOUBLE_EQ(2,batch.get(0)->getClassification().boundaries.get(0).t);
    EXPECT_DOUBLE_EQ(4,batch.get(0)->getClassification().boundaries.get(1).t);
    EXPECT_DOUBLE_EQ(3,batch.get(1)->getClassification().boundaries.get(0).t);
    EXPECT_DOUBLE_EQ(2,batch.get(2)->getClassification().boundaries.get(0).t);
    EXPECT_DOUBLE_EQ(4,batch.get(2)->getClassification().boundaries.get(1).t);
}
