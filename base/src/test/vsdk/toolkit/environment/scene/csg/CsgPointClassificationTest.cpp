#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgPointClassificationTest, PlacedSpheresAndNestedBooleanOperations) {
    // 1. Arrange
    SimpleBody a, b;
    a.setGeometry(new Sphere(2)); b.setGeometry(new Sphere(1));
    b.setPosition(Vector3Dd(1,0,0));
    CsgBodyOperand aOperand(a), bOperand(b);
    CsgTree united(CsgOperation::UNION), intersected(CsgOperation::INTERSECTION), difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(united.addOperand(aOperand)); ASSERT_TRUE(united.addOperand(bOperand));
    ASSERT_TRUE(intersected.addOperand(aOperand)); ASSERT_TRUE(intersected.addOperand(bOperand));
    ASSERT_TRUE(difference.addOperand(aOperand)); ASSERT_TRUE(difference.addOperand(bOperand));
    CsgTree nested(CsgOperation::INTERSECTION);
    ASSERT_TRUE(nested.addOperand(united));
    ASSERT_TRUE(nested.addOperand(aOperand));
    CsgTree empty(CsgOperation::UNION);

    // Action
    const GeometryContainment containment1 =
        CsgPointClassification::classify(united,Vector3Dd(-1,0,0),0.1);
    const GeometryContainment containment2 =
        CsgPointClassification::classify(united,Vector3Dd(4,0,0),0.1);
    const GeometryContainment containment3 =
        CsgPointClassification::classify(intersected,Vector3Dd(1,0,0),0.1);
    const GeometryContainment containment4 =
        CsgPointClassification::classify(intersected,Vector3Dd(-1,0,0),0.1);
    const GeometryContainment containment5 =
        CsgPointClassification::classify(difference,Vector3Dd(-1,0,0),0.1);
    const GeometryContainment containment6 =
        CsgPointClassification::classify(difference,Vector3Dd(1,0,0),0.1);
    const GeometryContainment containment7 =
        CsgPointClassification::classify(difference,Vector3Dd(0,0,0),0.1);
    const GeometryContainment containment8 =
        CsgPointClassification::classify(nested,Vector3Dd(-1,0,0),0.1);
    const GeometryContainment containment9 =
        CsgPointClassification::classify(nested,Vector3Dd(),-1);
    const GeometryContainment containment10 = CsgPointClassification::classify(empty,Vector3Dd(),0);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,containment1);
    EXPECT_EQ(GeometryContainment::Outside,containment2);
    EXPECT_EQ(GeometryContainment::Inside,containment3);
    EXPECT_EQ(GeometryContainment::Outside,containment4);
    EXPECT_EQ(GeometryContainment::Inside,containment5);
    EXPECT_EQ(GeometryContainment::Outside,containment6);
    EXPECT_EQ(GeometryContainment::Boundary,containment7);
    EXPECT_EQ(GeometryContainment::Inside,containment8);
    EXPECT_EQ(GeometryContainment::InvalidInput,containment9);
    EXPECT_EQ(GeometryContainment::InvalidInput,containment10);
}

TEST(CsgPointClassificationTest, PreservesUncertaintyAndProvesMaskedResults) {
    // 1. Arrange
    CsgTestOperand inside(GeometryContainment::Inside), outside(GeometryContainment::Outside);
    CsgTestOperand boundary(GeometryContainment::Boundary), unknown(GeometryContainment::Indeterminate);
    CsgTestOperand unsupported(GeometryContainment::Unsupported), invalid(GeometryContainment::InvalidInput);
    CsgTree hiddenBoundary(CsgOperation::UNION), exposedBoundary(CsgOperation::UNION);
    ASSERT_TRUE(hiddenBoundary.addOperand(inside));
    ASSERT_TRUE(hiddenBoundary.addOperand(boundary));
    ASSERT_TRUE(exposedBoundary.addOperand(outside));
    ASSERT_TRUE(exposedBoundary.addOperand(boundary));
    CsgTree unknownUnion(CsgOperation::UNION), unknownIntersection(CsgOperation::INTERSECTION);
    ASSERT_TRUE(unknownUnion.addOperand(outside));
    ASSERT_TRUE(unknownUnion.addOperand(unknown));
    ASSERT_TRUE(unknownIntersection.addOperand(inside));
    ASSERT_TRUE(unknownIntersection.addOperand(unsupported));
    CsgTree decisive(CsgOperation::INTERSECTION), malformed(CsgOperation::UNION);
    ASSERT_TRUE(decisive.addOperand(outside));
    ASSERT_TRUE(decisive.addOperand(unknown));
    ASSERT_TRUE(malformed.addOperand(inside));
    ASSERT_TRUE(malformed.addOperand(invalid));

    // Action
    const GeometryContainment containment1 =
        CsgPointClassification::classify(hiddenBoundary,Vector3Dd(),0.1);
    const GeometryContainment containment2 =
        CsgPointClassification::classify(exposedBoundary,Vector3Dd(),0.1);
    const GeometryContainment containment3 =
        CsgPointClassification::classify(unknownUnion,Vector3Dd(),0.1);
    const GeometryContainment containment4 =
        CsgPointClassification::classify(unknownIntersection,Vector3Dd(),0.1);
    const GeometryContainment containment5 =
        CsgPointClassification::classify(decisive,Vector3Dd(),0.1);
    const GeometryContainment containment6 =
        CsgPointClassification::classify(malformed,Vector3Dd(),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,containment1);
    EXPECT_EQ(GeometryContainment::Boundary,containment2);
    EXPECT_EQ(GeometryContainment::Indeterminate,containment3);
    EXPECT_EQ(GeometryContainment::Unsupported,containment4);
    EXPECT_EQ(GeometryContainment::Outside,containment5);
    EXPECT_EQ(GeometryContainment::InvalidInput,containment6);
}
