#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Bounds2Di.h"

TEST(Bounds2DiTest, CornersAndSize) {
    // Arrange
    const Bounds2Di box(Vector2Di(-10, 5), Vector2Di(30, 25));

    // Assert
    EXPECT_EQ(box.getMinimum(), Vector2Di(-10, 5));
    EXPECT_EQ(box.getMaximum(), Vector2Di(30, 25));
    EXPECT_EQ(box.getWidth(), 40);
    EXPECT_EQ(box.getHeight(), 20);
}

TEST(Bounds2DiTest, ContainsIncludesTheBorder) {
    // Arrange
    const Bounds2Di box(Vector2Di(0, 0), Vector2Di(10, 10));

    // Assert
    EXPECT_TRUE(box.contains(Vector2Di(0, 0)));
    EXPECT_TRUE(box.contains(Vector2Di(10, 10)));
    EXPECT_TRUE(box.contains(Vector2Di(5, 3)));
    EXPECT_FALSE(box.contains(Vector2Di(11, 5)));
    EXPECT_FALSE(box.contains(Vector2Di(5, -1)));
}

TEST(Bounds2DiTest, KeepsInvertedCorners) {
    // Arrange: a box written with its corners swapped contains nothing
    const Bounds2Di box(Vector2Di(10, 10), Vector2Di(0, 0));

    // Assert
    EXPECT_EQ(box.getMinimum(), Vector2Di(10, 10));
    EXPECT_FALSE(box.contains(Vector2Di(5, 5)));
}

TEST(Bounds2DiTest, EqualsHashCodeAndToString) {
    // Arrange
    const Bounds2Di a(Vector2Di(1, 2), Vector2Di(3, 4));
    java::String *text = a.toString();

    // Assert
    EXPECT_TRUE(a.equals(Bounds2Di(Vector2Di(1, 2), Vector2Di(3, 4))));
    EXPECT_EQ(a.hashCode(), Bounds2Di(Vector2Di(1, 2), Vector2Di(3, 4)).hashCode());
    EXPECT_FALSE(a.equals(Bounds2Di(Vector2Di(1, 2), Vector2Di(3, 5))));
    EXPECT_STREQ(text->c_str(), "[<1, 2>, <3, 4>]");
    delete text;
}
