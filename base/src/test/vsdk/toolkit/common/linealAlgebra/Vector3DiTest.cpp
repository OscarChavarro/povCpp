#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Vector3Di.h"

TEST(Vector3DiTest, DefaultIsOrigin) {
    // Action
    const Vector3Di v;

    // Assert
    EXPECT_EQ(v, Vector3Di(0, 0, 0));
}

TEST(Vector3DiTest, AddSubtractAndScale) {
    // Arrange
    const Vector3Di a(1, -2, 3);
    const Vector3Di b(10, 20, -30);

    // Action and assert
    EXPECT_EQ(a.add(b), Vector3Di(11, 18, -27));
    EXPECT_EQ(a.subtract(b), Vector3Di(-9, -22, 33));
    EXPECT_EQ(a.multiply(3), Vector3Di(3, -6, 9));
}

TEST(Vector3DiTest, PlaneProjectionAndConstructionFromPlane) {
    // Arrange
    const Vector3Di v(Vector2Di(4, 5), 6);

    // Action and assert
    EXPECT_EQ(v.z(), 6);
    EXPECT_EQ(v.xy(), Vector2Di(4, 5));
    EXPECT_EQ(v.withZ(-1), Vector3Di(4, 5, -1));
    EXPECT_EQ(v.withX(0).withY(0), Vector3Di(0, 0, 6));
}

TEST(Vector3DiTest, EqualsHashCodeAndToString) {
    // Arrange
    const Vector3Di a(1, 2, 3);
    java::String *text = a.toString();

    // Assert
    EXPECT_TRUE(a.equals(Vector3Di(1, 2, 3)));
    EXPECT_EQ(a.hashCode(), Vector3Di(1, 2, 3).hashCode());
    EXPECT_FALSE(a.equals(Vector3Di(3, 2, 1)));
    EXPECT_STREQ(text->c_str(), "<1, 2, 3>");
    delete text;
}
