#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSegmentClassification.txx"

TEST(CsgBodyOperandTest, StructuralTraversalFollowsThePlacedGeometryOptIn) {
    // 1. Arrange
    SimpleBody plain; plain.setGeometry(new Sphere(1));
    CsgBody composed(CsgOperation::UNION, CsgBodyEvaluator::ROTH);

    // Action
    CsgBodyOperand plainView(plain), composedView(composed);

    // Assert
    EXPECT_TRUE(plain.isStructuralTraversalSafe());
    EXPECT_TRUE(plainView.isStructuralTraversalSafe());
    EXPECT_FALSE(composedView.isStructuralTraversalSafe());
}
