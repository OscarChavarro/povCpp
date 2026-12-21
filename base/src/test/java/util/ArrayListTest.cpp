#include <gtest/gtest.h>
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/Iterator.h"
#include "java/util/NoSuchElementException.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

/*
Contract tests for `java::ArrayList`, the C++ emulation of
`java.util.ArrayList`: positional insertion and removal (with the Java
bounds checks), growth from the empty default state, value semantics of
copies and moves for element types that own memory, and the writable
element references the hot loops of the toolkit use.
*/

namespace {

/** Element that owns heap memory and counts its live instances. */
class OwningItem {
private:
    int *value;

public:
    static int liveInstances;

    OwningItem() : value(new int(0)) { liveInstances++; }
    explicit OwningItem(int v) : value(new int(v)) { liveInstances++; }
    OwningItem(const OwningItem &other) : value(new int(*other.value))
    {
        liveInstances++;
    }
    OwningItem &operator=(const OwningItem &other)
    {
        if ( this != &other ) {
            *value = *other.value;
        }
        return *this;
    }
    ~OwningItem()
    {
        delete value;
        liveInstances--;
    }

    int get() const { return *value; }
    void set(int v) { *value = v; }
    bool operator==(const OwningItem &other) const
    {
        return *value == *other.value;
    }
};

int OwningItem::liveInstances = 0;

java::ArrayList<int> listOf(int count)
{
    java::ArrayList<int> list;
    for ( int i = 0; i < count; i++ ) {
        list.add(i);
    }
    return list;
}

class OrderByKey {
public:
    bool operator()(const java::String &a, const java::String &b) const
    {
        return a.charAt(0) < b.charAt(0);
    }
};

}

TEST(ArrayListTest, StringElementsAreComparedWithEquals)
{
    // 1. Arrange
    java::ArrayList<java::String> list;

    // Action
    list.add("one");
    list.add("two");

    // Assert
    EXPECT_EQ(1, list.indexOf(java::String("two")));
    EXPECT_TRUE(list.contains(java::String("one")));

    // Action
    const bool removed1 = list.remove(java::String("one"));

    // Assert
    EXPECT_TRUE(removed1);

    // Action
    const bool removed2 = list.remove(java::String("one"));

    // Assert
    EXPECT_FALSE(removed2);
    EXPECT_EQ(1, list.size());
}

TEST(ArrayListTest, SortNullUsesCompareTo)
{
    // 1. Arrange
    java::ArrayList<java::String> list;
    list.add("pear");
    list.add("apple");
    list.add("fig");

    // Action
    list.sort(nullptr);

    // Assert
    EXPECT_STREQ("apple", list.get(0).c_str());
    EXPECT_STREQ("fig", list.get(1).c_str());
    EXPECT_STREQ("pear", list.get(2).c_str());
}

TEST(ArrayListTest, SortWithComparatorAndLambda)
{
    // 1. Arrange
    class Descending : public java::Comparator<int> {
      public:
        int compare(const int &a, const int &b) const override { return b - a; }
    };
    java::ArrayList<int> list;
    list.add(2);
    list.add(5);
    list.add(1);

    // Action
    list.sort(Descending());

    // Assert
    EXPECT_EQ(5, list.get(0));
    EXPECT_EQ(1, list.get(2));

    // Action
    list.sort([](const int &a, const int &b) { return a - b; });

    // Assert
    EXPECT_EQ(1, list.get(0));
    EXPECT_EQ(5, list.get(2));
}

TEST(ArrayListTest, DefaultListIsEmptyAndGrowsOnAdd)
{
    // 1. Arrange
    java::ArrayList<int> list;

    // Action
    const long size1 = list.size();
    const bool isEmpty = list.isEmpty();
    int* storage = ArrayListStorage::data(list);

    // Assert
    EXPECT_EQ(0, size1);
    EXPECT_TRUE(isEmpty);
    EXPECT_EQ(nullptr, storage);

    // Action / Assert
    for ( int i = 0; i < 1000; i++ ) {
        EXPECT_TRUE(list.add(i));
    }

    // Action
    const long size2 = list.size();

    // Assert
    ASSERT_EQ(1000, size2);
    for ( int i = 0; i < 1000; i++ ) {
        EXPECT_EQ(i, list.get(i));
    }
}

TEST(ArrayListTest, AddAtIndexOnEmptyListInsertsTheFirstElement)
{
    // 1. Arrange
    // Hidden defect: add(0, e) on a default list read Data[0] with no storage
    java::ArrayList<int> list;

    // Action
    list.add(0, 7);

    // Assert
    ASSERT_EQ(1, list.size());
    EXPECT_EQ(7, list.get(0));
}

TEST(ArrayListTest, AddAtIndexShiftsTheFollowingElements)
{
    // 1. Arrange
    java::ArrayList<int> list = listOf(3); // 0 1 2
    const int expected[] = {10, 0, 20, 1, 2, 30};

    // Action
    list.add(0, 10); // 10 0 1 2
    list.add(2, 20); // 10 0 20 1 2
    list.add(list.size(), 30); // 10 0 20 1 2 30

    // Assert
    ASSERT_EQ(6, list.size());
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(expected[i], list.get(i));
    }
}

TEST(ArrayListTest, RepeatedAddFirstReversesTheInsertionOrder)
{
    // 1. Arrange
    // As Java 21 `List.addFirst`, across several growths of the storage
    java::ArrayList<int> list;

    // Action
    for ( int i = 0; i < 100; i++ ) {
        list.add(0, i);
    }

    // Assert
    ASSERT_EQ(100, list.size());
    for ( int i = 0; i < 100; i++ ) {
        EXPECT_EQ(99 - i, list.get(i));
    }
}

TEST(ArrayListTest, AddAtIndexOutOfRangeThrowsAndKeepsTheList)
{
    // 1. Arrange
    java::ArrayList<int> list = listOf(3);
    java::ArrayList<int> empty;

    // Action / Assert
    EXPECT_THROW(list.add(-1, 5), java::IndexOutOfBoundsException);
    EXPECT_THROW(list.add(4, 5), java::IndexOutOfBoundsException);
    EXPECT_THROW(empty.add(1, 5), java::IndexOutOfBoundsException);

    // Assert
    ASSERT_EQ(3, list.size());
    EXPECT_EQ(0, list.get(0));
    EXPECT_EQ(2, list.get(2));
    EXPECT_EQ(0, empty.size());
}

TEST(ArrayListTest, RemoveAtIndexShiftsAndChecksBounds)
{
    // 1. Arrange
    java::ArrayList<int> list = listOf(5); // 0 1 2 3 4

    // Action
    list.remove(0L); // 1 2 3 4
    list.remove(2L); // 1 2 4

    // Assert
    ASSERT_EQ(3, list.size());
    EXPECT_EQ(1, list.get(0));
    EXPECT_EQ(2, list.get(1));
    EXPECT_EQ(4, list.get(2));

    // Action / Assert
    EXPECT_THROW(list.remove(-1L), java::IndexOutOfBoundsException);
    EXPECT_THROW(list.remove(3L), java::IndexOutOfBoundsException);

    // Assert
    EXPECT_EQ(3, list.size());
}

TEST(ArrayListTest, RemoveElementRemovesTheFirstEqualOne)
{
    // 1. Arrange
    java::ArrayList<java::String> list;
    list.add("a");
    list.add("b");
    list.add("a");

    // Action
    list.remove(java::String("a"));

    // Assert
    ASSERT_EQ(2, list.size());
    EXPECT_TRUE(list.get(0).equals("b"));
    EXPECT_TRUE(list.get(1).equals("a"));

    // Action
    list.remove(java::String("missing"));

    // Assert
    EXPECT_EQ(2, list.size());
}

TEST(ArrayListTest, SetIndexOfAndContains)
{
    // 1. Arrange
    java::ArrayList<int> list = listOf(4);

    // Action
    list.set(2, 42);

    // Assert
    EXPECT_EQ(2, list.indexOf(42));
    EXPECT_EQ(-1, list.indexOf(2));
    EXPECT_TRUE(list.contains(3));
    EXPECT_FALSE(list.contains(7));
}

TEST(ArrayListTest, ClearKeepsTheListUsable)
{
    // 1. Arrange
    java::ArrayList<java::String> list;
    list.add("first");
    list.add("second");

    // Action
    list.clear();

    // Assert
    EXPECT_TRUE(list.isEmpty());

    // Action
    list.add("third");

    // Assert
    ASSERT_EQ(1, list.size());
    EXPECT_TRUE(list.get(0).equals("third"));
}

TEST(ArrayListTest, OperatorBracketGivesAWritableReference)
{
    // 1. Arrange
    java::ArrayList<OwningItem> list;
    list.add(OwningItem(1));
    list.add(OwningItem(2));
    list.get(1).set(20);
    OwningItem &first = list.get(0);
    first.set(10);

    // Action
    const java::ArrayList<OwningItem> &view = list;

    // Assert
    EXPECT_EQ(10, list.get(0).get());
    EXPECT_EQ(20, list.get(1).get());
    EXPECT_EQ(20, view.get(1).get());
}

TEST(ArrayListTest, CopiesAreIndependentForOwningElements)
{
    // 1. Arrange
    const int before = OwningItem::liveInstances;

    // Action / Assert
    {
        java::ArrayList<OwningItem> original;
        for ( int i = 0; i < 25; i++ ) {
            original.add(OwningItem(i));
        }
        java::ArrayList<OwningItem> copy(original);
        java::ArrayList<OwningItem> assigned;
        assigned.add(OwningItem(-1));
        assigned = original;
        copy.get(0).set(100);
        assigned.get(1).set(200);
        EXPECT_EQ(0, original.get(0).get());
        EXPECT_EQ(1, original.get(1).get());
        EXPECT_EQ(100, copy.get(0).get());
        EXPECT_EQ(200, assigned.get(1).get());
        EXPECT_EQ(25, copy.size());
        EXPECT_EQ(25, assigned.size());
        assigned = assigned; // Self-assignment keeps the content
        EXPECT_EQ(25, assigned.size());
        EXPECT_EQ(200, assigned.get(1).get());
    }

    // Assert
    EXPECT_EQ(before, OwningItem::liveInstances);
}

TEST(ArrayListTest, MovesTransferTheStorage)
{
    // 1. Arrange
    java::ArrayList<java::String> source;
    source.add("x");
    source.add("y");
    java::ArrayList<java::String> target;

    // Action
    java::ArrayList<java::String> moved(static_cast<java::ArrayList<java::String> &&>(source));

    // Assert
    EXPECT_EQ(0, source.size());
    ASSERT_EQ(2, moved.size());
    EXPECT_TRUE(moved.get(1).equals("y"));

    // Action
    target.add("z");
    target = static_cast<java::ArrayList<java::String> &&>(moved);

    // Assert
    EXPECT_EQ(0, moved.size());
    ASSERT_EQ(2, target.size());
    EXPECT_TRUE(target.get(0).equals("x"));

    // Action
    source.add("again"); // A moved-from list stays usable

    // Assert
    EXPECT_EQ(1, source.size());
}

TEST(ArrayListTest, StringElementsKeepTheirOwnCopies)
{
    // 1. Arrange
    java::ArrayList<java::String> list;
    java::String text("name");
    list.add(text);
    text = "changed";

    // Action
    list.add(0, text);

    // Assert
    ASSERT_EQ(2, list.size());
    EXPECT_TRUE(list.get(0).equals("changed"));
    EXPECT_TRUE(list.get(1).equals("name"));
}

TEST(ArrayListTest, AddAllAppendsAndHandlesSelf)
{
    // 1. Arrange
    java::ArrayList<int> list = listOf(3);

    // Action
    list.addAll(list);

    // Assert
    ASSERT_EQ(6, list.size());
    EXPECT_EQ(2, list.get(5));
    EXPECT_TRUE(list.equals(list));
}

TEST(ArrayListTest, AddAllKeepsTheOrderGrowsAndCopiesItselfRepeatedly)
{
    // 1. Arrange: chars, whose stores may change any memory
    java::ArrayList<char> list;
    list.add('a');
    list.add('b');
    list.add('c');
    java::ArrayList<char> other;
    for ( int i = 0; i < 1000; i++ ) {
        other.add(static_cast<char>('0' + i % 10));
    }
    const java::ArrayList<char> empty;

    // Action
    const bool changedByOther = list.addAll(other);
    const bool changedByEmpty = list.addAll(empty);
    java::ArrayList<char> doubled;
    doubled.add('x');
    doubled.add('y');
    doubled.add('z');
    for ( int i = 0; i < 5; i++ ) {
        doubled.addAll(doubled);
    }

    // Assert
    EXPECT_TRUE(changedByOther);
    EXPECT_FALSE(changedByEmpty);
    ASSERT_EQ(1003, list.size());
    EXPECT_EQ('c', list.get(2));
    for ( int i = 0; i < 1000; i++ ) {
        EXPECT_EQ(static_cast<char>('0' + i % 10), list.get(3 + i));
    }
    ASSERT_EQ(96, doubled.size());
    for ( int i = 0; i < 96; i++ ) {
        EXPECT_EQ(static_cast<char>('x' + i % 3), doubled.get(i));
    }
}

TEST(ArrayListTest, AddAllOfStringsCopiesEachElement)
{
    // 1. Arrange
    java::ArrayList<java::String> list;
    list.add("first");
    java::ArrayList<java::String> other;
    other.add("second");

    // Action
    list.addAll(other);
    list.addAll(list);
    other.set(0, "changed");

    // Assert
    ASSERT_EQ(4, list.size());
    EXPECT_TRUE(list.get(1).equals("second"));
    EXPECT_TRUE(list.get(2).equals("first"));
    EXPECT_TRUE(list.get(3).equals("second"));
}

TEST(ArrayListTest, SortIsStable)
{
    // 1. Arrange
    java::ArrayList<java::String> list;
    list.add("b1");
    list.add("a1");
    list.add("b2");
    list.add("a2");
    const char *expected[] = {"a1", "a2", "b1", "b2"};

    // Action
    list.sort(OrderByKey());

    // Assert
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_TRUE(list.get(i).equals(expected[i]));
    }
}

TEST(ArrayListTest, IteratorVisitsTheElementsInOrder)
{
    // 1. Arrange
    java::ArrayList<int> list = listOf(5);
    int sum = 0;
    int expected = 0;

    // Action
    java::Iterator<int> iterator = list.iterator();

    // Action / Assert
    while ( iterator.hasNext() ) {
        int value = iterator.next();
        EXPECT_EQ(expected++, value);
        sum += value;
    }

    // Assert
    EXPECT_EQ(10, sum);

    // Action / Assert
    EXPECT_THROW(iterator.next(), java::NoSuchElementException);
    EXPECT_THROW(iterator.remove(), java::UnsupportedOperationException);
}
