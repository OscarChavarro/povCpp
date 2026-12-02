#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "java/util/HashMap.h"
#include "java/util/Iterator.h"
#include "java/util/NoSuchElementException.h"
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

TEST(JdkObjectsTest, EqualsUsesEqualsMethodOrIdentity)
{
    EXPECT_TRUE(java::Objects::equals(java::String("a"), java::String("a")));
    EXPECT_FALSE(java::Objects::equals(java::String("a"), java::String("b")));
    EXPECT_TRUE(java::Objects::equals(Point(3), Point(3)));
    EXPECT_TRUE(java::Objects::equals(4, 4));
    int value = 1;
    int other = 1;
    EXPECT_TRUE(java::Objects::equals(&value, &value));
    EXPECT_FALSE(java::Objects::equals(&value, &other));
}

TEST(JdkArrayListApiTest, StringElementsAreComparedWithEquals)
{
    java::ArrayList<java::String> list;
    list.add("one");
    list.add("two");
    EXPECT_EQ(1, list.indexOf(java::String("two")));
    EXPECT_TRUE(list.contains(java::String("one")));
    EXPECT_TRUE(list.remove(java::String("one")));
    EXPECT_FALSE(list.remove(java::String("one")));
    EXPECT_EQ(1, list.size());
}

TEST(JdkArrayListApiTest, SortNullUsesCompareTo)
{
    java::ArrayList<java::String> list;
    list.add("pear");
    list.add("apple");
    list.add("fig");
    list.sort(nullptr);
    EXPECT_STREQ("apple", list.get(0).c_str());
    EXPECT_STREQ("fig", list.get(1).c_str());
    EXPECT_STREQ("pear", list.get(2).c_str());
}

TEST(JdkArrayListApiTest, SortWithComparatorAndLambda)
{
    class Descending : public java::Comparator<int> {
      public:
        int compare(const int &a, const int &b) const override { return b - a; }
    };
    java::ArrayList<int> list;
    list.add(2);
    list.add(5);
    list.add(1);
    list.sort(Descending());
    EXPECT_EQ(5, list.get(0));
    EXPECT_EQ(1, list.get(2));
    list.sort([](const int &a, const int &b) { return a - b; });
    EXPECT_EQ(1, list.get(0));
    EXPECT_EQ(5, list.get(2));
}

TEST(JdkCollectionsApiTest, SwapExchangesTwoPositions)
{
    java::ArrayList<int> list;
    list.add(1);
    list.add(2);
    list.add(3);
    java::Collections::swap(list, 0, 2);
    EXPECT_EQ(3, list.get(0));
    EXPECT_EQ(1, list.get(2));
}

TEST(JdkTreeSetApiTest, IteratorFirstLastAndCopyToList)
{
    java::TreeSet<long> set;
    set.add(30);
    set.add(10);
    set.add(20);
    EXPECT_EQ(10, set.first());
    EXPECT_EQ(30, set.last());
    java::Iterator<long> iterator = set.iterator();
    long expected = 10;
    while ( iterator.hasNext() ) {
        EXPECT_EQ(expected, iterator.next());
        expected += 10;
    }
    EXPECT_THROW(iterator.next(), java::NoSuchElementException);

    java::TreeSet<double> values;
    values.add(2.5);
    values.add(-1.0);
    java::ArrayList<double> list(values);
    ASSERT_EQ(2, list.size());
    EXPECT_EQ(-1.0, list.get(0));
    EXPECT_EQ(2.5, list.get(1));

    java::TreeSet<int> empty;
    EXPECT_THROW(empty.first(), java::NoSuchElementException);
}

TEST(JdkTreeMapApiTest, KeySetAndValuesFollowKeyOrder)
{
    java::TreeMap<java::String, int> map;
    map.put("b", 2);
    map.put("c", 3);
    map.put("a", 1);
    java::ArrayList<java::String> keys(map.keySet());
    java::ArrayList<int> values = map.values();
    ASSERT_EQ(3, keys.size());
    EXPECT_STREQ("a", keys.get(0).c_str());
    EXPECT_STREQ("c", keys.get(2).c_str());
    EXPECT_EQ(1, values.get(0));
    EXPECT_EQ(3, values.get(2));
    EXPECT_EQ(2, *map.get(java::String("b")));
}

TEST(JdkHashMapApiTest, StringKeysAreComparedWithEquals)
{
    java::HashMap<java::String, int> map;
    java::String key("key");
    map.put(key, 7);
    EXPECT_TRUE(map.containsKey(java::String("key")));
    EXPECT_EQ(7, *map.get(java::String("key")));
}

TEST(JdkQueuesApiTest, ArrayDequeAndPriorityQueueIterators)
{
    java::ArrayDeque<int> deque;
    deque.addLast(2);
    deque.addFirst(1);
    deque.addLast(3);
    java::Iterator<int> dequeIterator = deque.iterator();
    int expected = 1;
    while ( dequeIterator.hasNext() ) {
        EXPECT_EQ(expected++, dequeIterator.next());
    }
    EXPECT_EQ(4, expected);

    java::PriorityQueue<int> queue;
    queue.add(5);
    queue.add(1);
    queue.add(3);
    java::Iterator<int> queueIterator = queue.iterator();
    int sum = 0;
    int count = 0;
    while ( queueIterator.hasNext() ) {
        sum += queueIterator.next();
        count++;
    }
    EXPECT_EQ(3, count);
    EXPECT_EQ(9, sum);
    EXPECT_EQ(1, queue.peek());
}
