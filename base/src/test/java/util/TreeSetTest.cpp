#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/util/Iterator.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

TEST(TreeSetTest, IteratorFirstLastAndCopyToList)
{
    // 1. Arrange
    java::TreeSet<long> set;
    long expected = 10;
    java::TreeSet<double> values;
    values.add(2.5);
    values.add(-1.0);
    java::ArrayList<double> list(values);
    java::TreeSet<int> empty;

    // Action
    set.add(30);
    set.add(10);
    set.add(20);

    // Assert
    EXPECT_EQ(10, set.first());
    EXPECT_EQ(30, set.last());

    // Action
    java::Iterator<long> iterator = set.iterator();

    // Action / Assert
    while ( iterator.hasNext() ) {
        EXPECT_EQ(expected, iterator.next());
        expected += 10;
    }
    EXPECT_THROW(iterator.next(), java::NoSuchElementException);

    // Assert
    ASSERT_EQ(2, list.size());
    EXPECT_EQ(-1.0, list.get(0));
    EXPECT_EQ(2.5, list.get(1));

    // Action / Assert
    EXPECT_THROW(empty.first(), java::NoSuchElementException);
}
