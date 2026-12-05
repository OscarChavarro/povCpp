#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/common/EntityListener.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"

namespace {

class RecordingListener : public EntityListener {
public:
    int updated = 0;
    int deleted = 0;
    Entity *lastSource = nullptr;

    virtual void notifyEntityEvent(const EntityEvent &event) override {
        lastSource = event.getSource();
        if ( event.getType() == EntityEvent::UPDATED ) {
            updated++;
        }
        else {
            deleted++;
        }
    }
};

}

TEST(EntityTest, GeometryConstructorsDeclareControlSpecifications) {
    // 1. Arrange
    Sphere sphere(1.0);
    Cone cone(1.0, 0.0, 2.0);
    Entity entity;

    // Action
    const long size1 = sphere.getControlSpecifications().size();
    const bool equal1 =
        sphere.getControlSpecifications().get(0).equals("double;radius;(0, INFINITE)");
    const long size2 = cone.getControlSpecifications().size();
    const bool equal2 =
        cone.getControlSpecifications().get(0).equals("double;bottomRadius;(0, INFINITE)");
    const bool equal3 =
        cone.getControlSpecifications().get(1).equals("double;topRadius;[0, INFINITE)");
    const bool equal4 =
        cone.getControlSpecifications().get(2).equals("double;height;(0, INFINITE)");
    const long size3 = entity.getControlSpecifications().size();

    // Assert
    ASSERT_EQ(1, size1);
    EXPECT_TRUE(equal1);
    ASSERT_EQ(3, size2);
    EXPECT_TRUE(equal2);
    EXPECT_TRUE(equal3);
    EXPECT_TRUE(equal4);
    EXPECT_EQ(0, size3);
}

TEST(EntityTest, SemanticAccessorsForSphereAndCone) {
    // 1. Arrange
    Sphere sphere(1.0);
    sphere.setRadius(2.5);
    Cone cone(1.0, 0.5, 2.0);
    cone.setBottomRadius(3.0);
    cone.setTopRadius(0.0);

    // Action
    cone.setHeight(4.0);

    // Assert
    EXPECT_DOUBLE_EQ(2.5, sphere.getRadius());
    EXPECT_DOUBLE_EQ(6.25, sphere.getRadiusSquared());
    EXPECT_DOUBLE_EQ(3.0, cone.getBottomRadius());
    EXPECT_DOUBLE_EQ(0.0, cone.getTopRadius());
    EXPECT_DOUBLE_EQ(4.0, cone.getHeight());
}

TEST(EntityTest, UpdateAndDisposeNotifySubscribers) {
    // 1. Arrange
    RecordingListener listener;
    Sphere sphere(1.0);
    sphere.addEntityListener(&listener);
    sphere.addEntityListener(&listener);

    // Action
    sphere.update();

    // Assert
    EXPECT_EQ(1, listener.updated);
    EXPECT_EQ(&sphere, listener.lastSource);

    // Action
    sphere.dispose();
    sphere.update();

    // Assert
    EXPECT_EQ(1, listener.deleted);
    EXPECT_EQ(1, listener.updated);
}

TEST(EntityTest, DestructorEmitsDeleted) {
    // 1. Arrange
    RecordingListener listener;

    // Action
    {
        Cone cone(1.0, 0.0, 2.0);
        cone.addEntityListener(&listener);
    }

    // Assert
    EXPECT_EQ(1, listener.deleted);
}

TEST(EntityTest, CopiesKeepSpecificationsButNotSubscribers) {
    // 1. Arrange
    RecordingListener listener;
    Sphere original(1.0);
    original.addEntityListener(&listener);

    Sphere copy(original);

    // Action
    copy.update();

    // Assert
    EXPECT_EQ(0, listener.updated);
    EXPECT_EQ(1, copy.getControlSpecifications().size());

    // Action
    original.removeEntityListener(&listener);
    original.update();

    // Assert
    EXPECT_EQ(0, listener.updated);
}
