#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilter.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointProof.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRaySurfaceEvents.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSegmentClassification.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"
#include "vsdk/toolkit/environment/scene/csg/CsgVersionStamp.h"

static const Ray alongX = Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));

TEST(CsgVersionStampTest, ResultsDetectEditsOfBorrowedOperands) {
    // 1. Arrange
    SimpleBody left, right;
    left.setGeometry(new Sphere(1)); right.setGeometry(new Sphere(1));
    right.setPosition(Vector3Dd(1.5,0,0));
    CsgBodyOperand a(left), b(right);
    CsgTree inner(CsgOperation::UNION);
    ASSERT_TRUE(inner.addOperand(a)); ASSERT_TRUE(inner.addOperand(b));
    CsgPlacedExpression placed(inner);
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(placed));
    CsgRayClassification result;
    SimpleBody extra;
    extra.setGeometry(new Sphere(0.5));
    CsgBodyOperand c(extra);
    CsgPointProof proof;
    CsgRaySurfaceEvents events;
    // A view that does not track its edits can never be proven current.
    CsgTestOperand untracked(GeometryContainment::Inside);
    CsgTree opaque(CsgOperation::UNION);
    ASSERT_TRUE(opaque.addOperand(a));
    ASSERT_TRUE(opaque.addOperand(untracked));
    CsgVersionStamp stamp;

    // Action
    const RaySolidQueryStatus status1 =
        CsgRothRayClassifier::classify(root,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status1);
    EXPECT_TRUE(result.getVersions().isComplete());
    EXPECT_TRUE(result.getVersions().isCurrent());

    // Action
    right.setPosition(Vector3Dd(1.4,0,0));

    // Assert
    EXPECT_FALSE(result.getVersions().isCurrent());

    // Action
    const RaySolidQueryStatus status2 =
        CsgRothRayClassifier::classify(root,alongX,RayCrossingQuery(0,20),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status2);
    EXPECT_TRUE(result.getVersions().isCurrent());

    // Action
    const AffinePlacementStatus status3 = placed.setAffinePlacement(
        Matrix4x4d().translation(1,0,0),Matrix4x4d().translation(-1,0,0));

    // Assert
    ASSERT_EQ(AffinePlacementStatus::Valid,status3);
    EXPECT_FALSE(result.getVersions().isCurrent());

    // Action
    const RaySolidQueryStatus status4 =
        CsgRothRayClassifier::classify(root,alongX,RayCrossingQuery(0,20),result);
    const bool operandAdded = inner.addOperand(c);
    const GeometryContainment containment =
        CsgPointClassification::classifyWithProof(root,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status4);
    ASSERT_TRUE(operandAdded);
    EXPECT_FALSE(result.getVersions().isCurrent());
    EXPECT_EQ(GeometryContainment::Inside, containment);
    ASSERT_TRUE(proof.isAvailable());
    EXPECT_TRUE(proof.getVersions().isCurrent());

    // Action
    left.setPosition(Vector3Dd(0,0.1,0));
    const RaySolidQueryStatus status5 = CsgCrossingMembershipFilter::select(
        root,alongX,RayCrossingQuery(0,20),1e-9,events);

    // Assert
    EXPECT_FALSE(proof.getVersions().isCurrent());
    ASSERT_EQ(RaySolidQueryStatus::Supported, status5);
    EXPECT_TRUE(events.getVersions().isCurrent());

    // Action
    extra.setPosition(Vector3Dd(0,0.2,0));

    // Assert
    EXPECT_FALSE(events.getVersions().isCurrent());

    // Action
    const bool captured = stamp.capture(opaque);

    // Assert
    ASSERT_TRUE(captured);
    EXPECT_TRUE(stamp.isCaptured());
    EXPECT_FALSE(stamp.isComplete());
    EXPECT_FALSE(stamp.isCurrent());
}
