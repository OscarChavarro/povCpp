#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

TEST(TreeMapTest, KeySetAndValuesFollowKeyOrder)
{
    // 1. Arrange
    java::TreeMap<java::String, int> map;
    map.put("b", 2);
    map.put("c", 3);
    map.put("a", 1);

    // Action
    java::ArrayList<java::String> keys(map.keySet());
    java::ArrayList<int> values = map.values();

    // Assert
    ASSERT_EQ(3, keys.size());
    EXPECT_STREQ("a", keys.get(0).c_str());
    EXPECT_STREQ("c", keys.get(2).c_str());
    EXPECT_EQ(1, values.get(0));
    EXPECT_EQ(3, values.get(2));
    EXPECT_EQ(2, *map.get(java::String("b")));
}
