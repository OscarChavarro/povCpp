#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

TEST(JdkCollectionsApiTest, SwapExchangesTwoPositions)
{
    // 1. Arrange
    java::ArrayList<int> list;
    list.add(1);
    list.add(2);
    list.add(3);

    // Action
    java::Collections::swap(list, 0, 2);

    // Assert
    EXPECT_EQ(3, list.get(0));
    EXPECT_EQ(1, list.get(2));
}
