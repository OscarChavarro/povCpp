#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(GeometryBoundsTest, TransformsAllCornersAndReportsInvalidPlacement) {
    // 1. Arrange
    GeometryBounds local;
    ASSERT_TRUE(local.setFinite(Vector3Dd(1,2,3), Vector3Dd(3,4,5)));
    Matrix4x4d placement = Matrix4x4d::identityMatrix().withVal(0,0,-1)
        .withVal(0,1,2).withVal(0,3,10);
    GeometryBounds empty;
    empty.setEmpty();
    GeometryBounds unbounded;
    unbounded.setUnbounded();

    // Action
    const GeometryBounds world = local.transformed(placement);
    const GeometryBounds transformed1 = local.transformed(placement.withVal(3,0,1));
    const GeometryBounds transformed2 =
        local.transformed(placement.withVal(0,0,java::Double::POSITIVE_INFINITY));
    const GeometryBounds transformed3 = empty.transformed(placement);
    const GeometryBounds transformed4 = unbounded.transformed(placement);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, world.getKind());
    EXPECT_DOUBLE_EQ(11, world.getMinimum().x());
    EXPECT_DOUBLE_EQ(17, world.getMaximum().x());
    EXPECT_DOUBLE_EQ(2, world.getMinimum().y());
    EXPECT_DOUBLE_EQ(4, world.getMaximum().y());
    EXPECT_DOUBLE_EQ(3, world.getMinimum().z());
    EXPECT_DOUBLE_EQ(5, world.getMaximum().z());
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, transformed1.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, transformed2.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Empty, transformed3.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Unbounded, transformed4.getKind());
}

TEST(GeometryBoundsTest, BodyUsesItsPlacementAndGeometry) {
    // 1. Arrange
    SimpleBody body;
    body.setGeometry(new Sphere(2));
    body.setPosition(Vector3Dd(5,0,0));
    body.setScale(Vector3Dd(-2,1,1));
    GeometryBounds bounds;
    SimpleBody empty;

    // Action
    body.getWorldBounds(bounds);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_DOUBLE_EQ(1, bounds.getMinimum().x());
    EXPECT_DOUBLE_EQ(9, bounds.getMaximum().x());
    EXPECT_DOUBLE_EQ(-2, bounds.getMinimum().y());
    EXPECT_DOUBLE_EQ(2, bounds.getMaximum().y());

    // Action
    empty.getWorldBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Empty, bounds.getKind());
}

TEST(GeometryBoundsTest, EnclosingPreservesUnknownAndUnboundedStates) {
    // 1. Arrange
    GeometryBounds first, second, empty, unknown, indeterminate, unbounded;
    ASSERT_TRUE(first.setFinite(Vector3Dd(-2,1,3), Vector3Dd(1,4,5)));
    ASSERT_TRUE(second.setFinite(Vector3Dd(0,-3,4), Vector3Dd(5,2,7)));
    empty.setEmpty();
    indeterminate.setIndeterminate();
    unbounded.setUnbounded();

    // Action
    const GeometryBounds combined = first.enclosing(second);
    const GeometryBounds enclosing1 = empty.enclosing(first);
    const GeometryBounds enclosing2 = first.enclosing(unbounded);
    const GeometryBounds enclosing3 = unbounded.enclosing(unknown);
    const GeometryBounds enclosing4 = unknown.enclosing(indeterminate);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, combined.getKind());
    EXPECT_DOUBLE_EQ(-2, combined.getMinimum().x());
    EXPECT_DOUBLE_EQ(-3, combined.getMinimum().y());
    EXPECT_DOUBLE_EQ(7, combined.getMaximum().z());
    EXPECT_EQ(GeometryBounds::Kind::Finite, enclosing1.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Unbounded, enclosing2.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Unsupported, enclosing3.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, enclosing4.getKind());
}

TEST(GeometryBoundsTest, ExplicitStatesAndSphereBounds) {
    // 1. Arrange
    GeometryBounds bounds;
    Sphere sphere(2);
    Box box(1,1,1);

    // Action
    const GeometryBounds::Kind kind = bounds.getKind();
    sphere.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unsupported, kind);
    EXPECT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_DOUBLE_EQ(-2, bounds.getMinimum().x());
    EXPECT_DOUBLE_EQ(2, bounds.getMaximum().z());

    // Action
    box.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());

    // Action
    bounds.setEmpty();

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Empty, bounds.getKind());

    // Action
    bounds.setUnbounded();

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unbounded, bounds.getKind());

    // Action
    const bool finiteSet1 = bounds.setFinite(Vector3Dd(2,0,0), Vector3Dd(1,1,1));

    // Assert
    EXPECT_FALSE(finiteSet1);
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, bounds.getKind());

    // Action
    const bool finiteSet2 =
        bounds.setFinite(Vector3Dd(), Vector3Dd(java::Double::POSITIVE_INFINITY,1,1));

    // Assert
    EXPECT_FALSE(finiteSet2);
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, bounds.getKind());
}
