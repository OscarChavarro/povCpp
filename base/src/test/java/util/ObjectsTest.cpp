#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/Objects.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

namespace {

struct Point {
    int x;
    Point() : x(0) {}
    explicit Point(int inX) : x(inX) {}
    bool equals(const Point &other) const { return x == other.x; }
};

}

TEST(ObjectsTest, EqualsUsesEqualsMethodOrIdentity)
{
    // 1. Arrange
    int value = 1;
    int other = 1;

    // Action
    const bool equal1 = java::Objects::equals(java::String("a"), java::String("a"));
    const bool equal2 = java::Objects::equals(java::String("a"), java::String("b"));
    const bool equal3 = java::Objects::equals(Point(3), Point(3));
    const bool equal4 = java::Objects::equals(4, 4);
    const bool equal5 = java::Objects::equals(&value, &value);
    const bool equal6 = java::Objects::equals(&value, &other);

    // Assert
    EXPECT_TRUE(equal1);
    EXPECT_FALSE(equal2);
    EXPECT_TRUE(equal3);
    EXPECT_TRUE(equal4);
    EXPECT_TRUE(equal5);
    EXPECT_FALSE(equal6);
}
