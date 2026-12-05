#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgStructureTest, OrderedBorrowedOperandsAndNestedTreesPreserveIdentity) {
    // 1. Arrange
    SimpleBody first, second;
    first.setGeometry(new Sphere(1));
    second.setGeometry(new Sphere(2));
    second.setPosition(Vector3Dd(4,0,0));
    CsgBodyOperand firstOperand(first), secondOperand(second);
    CsgTree difference(CsgOperation::DIFFERENCE);
    Matrix4x4d forward, inverse;
    CsgTree root(CsgOperation::UNION);

    // Action
    const bool operandAdded1 = difference.addOperand(firstOperand);

    // Assert
    ASSERT_TRUE(operandAdded1);

    // Action
    const bool operandAdded2 = difference.addOperand(secondOperand);

    // Assert
    ASSERT_TRUE(operandAdded2);
    EXPECT_EQ(CsgOperation::DIFFERENCE,difference.getOperation());
    ASSERT_EQ(2,difference.getOperandCount());
    EXPECT_EQ(first.getGeometry(),difference.getOperand(0)->getGeometry());
    EXPECT_EQ(second.getGeometry(),difference.getOperand(1)->getGeometry());
    EXPECT_EQ(nullptr,difference.getOperand(0)->getChildExpression());
    EXPECT_DOUBLE_EQ(4,difference.getOperand(1)->getAffinePlacement().multiply(Vector3Dd()).x());

    // Action
    const AffinePlacementStatus status =
        difference.getOperand(1)->queryAffinePlacement(forward,inverse);

    // Assert
    ASSERT_EQ(AffinePlacementStatus::Valid,status);
    EXPECT_DOUBLE_EQ(-4,inverse.multiply(Vector3Dd()).x());

    // Action
    second.setPosition(Vector3Dd(7,0,0));

    // Assert
    EXPECT_DOUBLE_EQ(7,difference.getOperand(1)->getAffinePlacement().multiply(Vector3Dd()).x());
    EXPECT_EQ(nullptr,difference.getOperand(-1)); EXPECT_EQ(nullptr,difference.getOperand(2));

    // Action
    const bool operandAdded3 = difference.addOperand(difference);
    const bool operandAdded4 = root.addOperand(difference);

    // Assert
    EXPECT_FALSE(operandAdded3);
    ASSERT_TRUE(operandAdded4);
    EXPECT_EQ(&difference,root.getOperand(0)->getChildExpression());
    EXPECT_EQ(nullptr,root.getOperand(0)->getGeometry());
    EXPECT_EQ(CsgOperation::DIFFERENCE,root.getOperand(0)->getChildExpression()->getOperation());

    // Action
    const bool operandAdded5 = difference.addOperand(root);

    // Assert
    EXPECT_FALSE(operandAdded5);
    EXPECT_EQ(2,difference.getOperandCount());
}
