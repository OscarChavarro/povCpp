#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

TEST(Vector2DiTest, DefaultIsOrigin) {
    // Action
    const Vector2Di v;

    // Assert
    EXPECT_EQ(v.x(), 0);
    EXPECT_EQ(v.y(), 0);
}

TEST(Vector2DiTest, AddSubtractAndScale) {
    // Arrange
    const Vector2Di a(3, -4);
    const Vector2Di b(-1, 6);

    // Action and assert
    EXPECT_EQ(a.add(b), Vector2Di(2, 2));
    EXPECT_EQ(a.subtract(b), Vector2Di(4, -10));
    EXPECT_EQ(a.multiply(-2), Vector2Di(-6, 8));
}

TEST(Vector2DiTest, WithReplacesOneCoordinate) {
    // Arrange
    const Vector2Di v(7, 9);

    // Action and assert
    EXPECT_EQ(v.withX(1), Vector2Di(1, 9));
    EXPECT_EQ(v.withY(1), Vector2Di(7, 1));
    EXPECT_EQ(v, Vector2Di(7, 9));
}

TEST(Vector2DiTest, EqualsAndHashCode) {
    // Arrange
    const Vector2Di a(65536, -32768);
    const Vector2Di b(65536, -32768);
    const Vector2Di c(-32768, 65536);

    // Assert
    EXPECT_TRUE(a.equals(b));
    EXPECT_EQ(a.hashCode(), b.hashCode());
    EXPECT_FALSE(a.equals(c));
    EXPECT_TRUE(a != c);
}

TEST(Vector2DiTest, ToString) {
    // Action
    java::String *text = Vector2Di(-3, 12).toString();

    // Assert
    EXPECT_STREQ(text->c_str(), "<-3, 12>");
    delete text;
}
