#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointAttribution.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgPointAttributionTest, ReportsAllCoincidentOwnersAndDifferenceOrientation) {
    // 1. Arrange
    SimpleBody outer, inner, equalInner;
    outer.setGeometry(new Sphere(2)); inner.setGeometry(new Sphere(1));
    equalInner.setGeometry(new Sphere(1));
    CsgBodyOperand a(outer), b(inner), c(equalInner);
    CsgTree united(CsgOperation::UNION), difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(united.addOperand(b)); ASSERT_TRUE(united.addOperand(c));
    ASSERT_TRUE(difference.addOperand(a)); ASSERT_TRUE(difference.addOperand(b));
    ASSERT_TRUE(difference.addOperand(c));
    CsgPointAttribution owners;

    // Action
    const GeometryContainment containment1 =
        CsgPointClassification::classifyWithAttribution(united,Vector3Dd(1,0,0),0.01,owners);

    // Assert
    ASSERT_EQ(GeometryContainment::Boundary,containment1);
    ASSERT_TRUE(owners.isComplete()); ASSERT_EQ(2,owners.getCount());
    EXPECT_EQ(&b,owners.getOwner(0)->getOperand(0));
    EXPECT_EQ(&c,owners.getOwner(1)->getOperand(0));
    EXPECT_FALSE(owners.getOwner(0)->isReversed()); EXPECT_FALSE(owners.getOwner(1)->isReversed());

    // Action
    const GeometryContainment containment2 =
        CsgPointClassification::classifyWithAttribution(difference,Vector3Dd(1,0,0),0.01,owners);

    // Assert
    ASSERT_EQ(GeometryContainment::Boundary,containment2);
    ASSERT_EQ(2,owners.getCount());
    EXPECT_TRUE(owners.getOwner(0)->isReversed()); EXPECT_TRUE(owners.getOwner(1)->isReversed());
    EXPECT_EQ(nullptr,owners.getOwner(2));
}

TEST(CsgPointAttributionTest, ExcludesHiddenCancellationAndRejectsAmbiguity) {
    // 1. Arrange
    SimpleBody hidden,visible,nearby;
    hidden.setGeometry(new Sphere(1)); visible.setGeometry(new Sphere(1));
    nearby.setGeometry(new Sphere(1));
    nearby.setPosition(Vector3Dd(0.0001,0,0));
    CsgBodyOperand a(hidden), b(visible), c(nearby);
    CsgTree cancelled(CsgOperation::DIFFERENCE); ASSERT_TRUE(cancelled.addOperand(a));
    ASSERT_TRUE(cancelled.addOperand(a));
    CsgTree root(CsgOperation::UNION); ASSERT_TRUE(root.addOperand(cancelled));
    ASSERT_TRUE(root.addOperand(b));
    CsgPointAttribution owners;
    CsgTree ambiguous(CsgOperation::UNION);
    ASSERT_TRUE(ambiguous.addOperand(b)); ASSERT_TRUE(ambiguous.addOperand(c));

    // Action
    const GeometryContainment containment1 =
        CsgPointClassification::classifyWithAttribution(root,Vector3Dd(1,0,0),0.01,owners);

    // Assert
    ASSERT_EQ(GeometryContainment::Boundary,containment1);
    ASSERT_EQ(1,owners.getCount()); EXPECT_EQ(&b,owners.getOwner(0)->getOperand(0));

    // Action
    const GeometryContainment containment2 =
        CsgPointClassification::classifyWithAttribution(ambiguous,Vector3Dd(1,0,0),0.01,owners);

    // Assert
    EXPECT_EQ(GeometryContainment::Indeterminate,containment2);
    EXPECT_FALSE(owners.isComplete()); EXPECT_EQ(0,owners.getCount());
}

TEST(CsgPointAttributionTest, RetainsPlacedNestedDifferenceOwners) {
    // 1. Arrange
    SimpleBody outer, inner, duplicate;
    outer.setGeometry(new Sphere(2)); inner.setGeometry(new Sphere(1));
    duplicate.setGeometry(new Sphere(1));
    CsgBodyOperand a(outer),b(inner),c(duplicate);
    CsgTree child(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(child.addOperand(a)); ASSERT_TRUE(child.addOperand(b));
    ASSERT_TRUE(child.addOperand(c));
    CsgPlacedExpression placed(child);
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(
        Matrix4x4d().translation(3,0,0).multiply(Matrix4x4d().scale(2,1,1)),
        Matrix4x4d().scale(0.5,1,1).multiply(Matrix4x4d().translation(-3,0,0))));
    CsgTree root(CsgOperation::UNION); ASSERT_TRUE(root.addOperand(placed));
    CsgPointAttribution owners;

    // Action
    const GeometryContainment containment =
        CsgPointClassification::classifyWithAttribution(root,Vector3Dd(5,0,0),0.1,owners);

    // Assert
    ASSERT_EQ(GeometryContainment::Boundary,containment);
    ASSERT_EQ(2,owners.getCount());
    EXPECT_EQ(&placed,owners.getOwner(0)->getOperand(0));
    EXPECT_EQ(&b,owners.getOwner(0)->getOperand(1));
    EXPECT_EQ(&placed,owners.getOwner(1)->getOperand(0));
    EXPECT_EQ(&c,owners.getOwner(1)->getOperand(1));
    EXPECT_TRUE(owners.getOwner(0)->isReversed()); EXPECT_TRUE(owners.getOwner(1)->isReversed());
}
