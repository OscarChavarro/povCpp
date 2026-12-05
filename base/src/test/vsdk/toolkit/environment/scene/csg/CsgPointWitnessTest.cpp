#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointWitness.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgPointWitnessTest, RecordsDecisivePathAndDifferenceOrientation) {
    // 1. Arrange
    SimpleBody outer, inner;
    outer.setGeometry(new Sphere(2)); inner.setGeometry(new Sphere(1));
    CsgBodyOperand a(outer), b(inner);
    CsgTree difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(difference.addOperand(a)); ASSERT_TRUE(difference.addOperand(b));
    CsgPlacedExpression placed(difference);
    const Matrix4x4d forward=Matrix4x4d().translation(3,0,0);
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(forward,Matrix4x4d().translation(-3,0,0)));
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(placed));
    CsgPointWitness witness;

    // Action
    const GeometryContainment containment1 =
        CsgPointClassification::classifyWithWitness(root,Vector3Dd(3,0,0),0.1,witness);

    // Assert
    ASSERT_EQ(GeometryContainment::Outside,containment1);
    ASSERT_EQ(2,witness.getLength());
    EXPECT_EQ(&placed,witness.getOperand(0)); EXPECT_EQ(&b,witness.getOperand(1));
    EXPECT_TRUE(witness.isReversed());
    EXPECT_EQ(nullptr,witness.getOperand(-1)); EXPECT_EQ(nullptr,witness.getOperand(2));

    // Action
    // Inside a difference requires both operands, so a single-leaf proof is unavailable.
    const GeometryContainment containment2 =
        CsgPointClassification::classifyWithWitness(root,Vector3Dd(4.5,0,0),0.05,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,containment2);
    EXPECT_FALSE(witness.isAvailable()); EXPECT_FALSE(witness.isReversed());

    // Action
    const GeometryContainment containment3 =
        CsgPointClassification::classifyWithWitness(root,Vector3Dd(),-1,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::InvalidInput,containment3);
    EXPECT_FALSE(witness.isAvailable());
}

TEST(CsgPointWitnessTest, CertifiesOnlyExposedBoundaries) {
    // 1. Arrange
    SimpleBody outer, inner, distant;
    outer.setGeometry(new Sphere(2)); inner.setGeometry(new Sphere(1));
    distant.setGeometry(new Sphere(1));
    distant.setPosition(Vector3Dd(10,0,0));
    CsgBodyOperand a(outer), b(inner), c(distant);
    CsgTree united(CsgOperation::UNION), intersected(CsgOperation::INTERSECTION), difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(united.addOperand(a)); ASSERT_TRUE(united.addOperand(c));
    ASSERT_TRUE(intersected.addOperand(a)); ASSERT_TRUE(intersected.addOperand(b));
    ASSERT_TRUE(difference.addOperand(a)); ASSERT_TRUE(difference.addOperand(b));
    CsgPointWitness witness;
    CsgBodyOperand repeatedInner(inner);
    CsgTree coincident(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(coincident.addOperand(b)); ASSERT_TRUE(coincident.addOperand(b));

    // Action
    const GeometryContainment containment1 =
        CsgPointClassification::classifyWithWitness(united,Vector3Dd(2,0,0),0.01,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,containment1);
    ASSERT_EQ(1,witness.getLength()); EXPECT_EQ(&a,witness.getOperand(0));
    EXPECT_FALSE(witness.isReversed());

    // Action
    const GeometryContainment containment2 =
        CsgPointClassification::classifyWithWitness(intersected,Vector3Dd(1,0,0),0.01,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,containment2);
    ASSERT_EQ(1,witness.getLength()); EXPECT_EQ(&b,witness.getOperand(0));
    EXPECT_FALSE(witness.isReversed());

    // Action
    const GeometryContainment containment3 =
        CsgPointClassification::classifyWithWitness(difference,Vector3Dd(1,0,0),0.01,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,containment3);
    ASSERT_EQ(1,witness.getLength()); EXPECT_EQ(&b,witness.getOperand(0));
    EXPECT_TRUE(witness.isReversed());

    // Action
    const bool repeatedAdded = difference.addOperand(repeatedInner);
    const GeometryContainment containment4 =
        CsgPointClassification::classifyWithWitness(difference,Vector3Dd(1,0,0),0.01,witness);

    // Assert
    ASSERT_TRUE(repeatedAdded);
    EXPECT_EQ(GeometryContainment::Boundary,containment4);
    ASSERT_EQ(1,witness.getLength()); EXPECT_EQ(&b,witness.getOperand(0));
    EXPECT_TRUE(witness.isReversed());

    // Action
    const GeometryContainment containment5 =
        CsgPointClassification::classifyWithWitness(coincident,Vector3Dd(1,0,0),0.01,witness);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,containment5);
    EXPECT_FALSE(witness.isAvailable());
}
