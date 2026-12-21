#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

TEST(JdkCollectionsApiTest, NCopiesGivesNEqualElements)
{
    // 1. Arrange: lengths around the powers of two, where the list is added
    // to itself, and between them
    const long lengths[] = {0, 1, 2, 3, 7, 8, 9, 1000, 1024, 1025};

    for ( int l = 0; l < 10; l++ ) {
        // Action
        const java::ArrayList<char> chars = java::Collections::nCopies(lengths[l], 'z');
        const java::ArrayList<java::String> texts = java::Collections::nCopies(lengths[l], java::String("sky"));

        // Assert
        ASSERT_EQ(lengths[l], chars.size());
        ASSERT_EQ(lengths[l], texts.size());
        for ( long i = 0; i < lengths[l]; i++ ) {
            EXPECT_EQ('z', chars.get(i));
            EXPECT_TRUE(texts.get(i).equals("sky"));
        }
    }
}

TEST(JdkCollectionsApiTest, NCopiesGivesAListThatCanBeModified)
{
    // 1. Arrange
    java::ArrayList<java::String> list = java::Collections::nCopies(3L, java::String("a"));

    // Action
    list.set(1, "b");
    list.add("c");

    // Assert
    ASSERT_EQ(4, list.size());
    EXPECT_TRUE(list.get(0).equals("a"));
    EXPECT_TRUE(list.get(1).equals("b"));
    EXPECT_TRUE(list.get(2).equals("a"));
}

TEST(JdkCollectionsApiTest, NCopiesOfANegativeLengthThrows)
{
    // Action and assert: as Java, IllegalArgumentException
    EXPECT_THROW(java::Collections::nCopies(-1L, 0), java::IllegalArgumentException);
}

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
