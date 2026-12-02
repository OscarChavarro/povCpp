#include <gtest/gtest.h>

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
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

TEST(JavaArrayListTest, DefaultListIsEmptyAndGrowsOnAdd)
{
    java::ArrayList<int> list;
    EXPECT_EQ(0, list.size());
    EXPECT_TRUE(list.isEmpty());
    EXPECT_EQ(nullptr, ArrayListStorage::data(list));
    for ( int i = 0; i < 1000; i++ ) {
        EXPECT_TRUE(list.add(i));
    }
    ASSERT_EQ(1000, list.size());
    for ( int i = 0; i < 1000; i++ ) {
        EXPECT_EQ(i, list.get(i));
    }
}

TEST(JavaArrayListTest, AddAtIndexOnEmptyListInsertsTheFirstElement)
{
    // Hidden defect: add(0, e) on a default list read Data[0] with no storage
    java::ArrayList<int> list;
    list.add(0, 7);
    ASSERT_EQ(1, list.size());
    EXPECT_EQ(7, list.get(0));
}

TEST(JavaArrayListTest, AddAtIndexShiftsTheFollowingElements)
{
    java::ArrayList<int> list = listOf(3); // 0 1 2
    list.add(0, 10);                       // 10 0 1 2
    list.add(2, 20);                       // 10 0 20 1 2
    list.add(list.size(), 30);             // 10 0 20 1 2 30
    const int expected[] = {10, 0, 20, 1, 2, 30};
    ASSERT_EQ(6, list.size());
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(expected[i], list.get(i));
    }
}

TEST(JavaArrayListTest, RepeatedAddFirstReversesTheInsertionOrder)
{
    // As Java 21 `List.addFirst`, across several growths of the storage
    java::ArrayList<int> list;
    for ( int i = 0; i < 100; i++ ) {
        list.add(0, i);
    }
    ASSERT_EQ(100, list.size());
    for ( int i = 0; i < 100; i++ ) {
        EXPECT_EQ(99 - i, list.get(i));
    }
}

TEST(JavaArrayListTest, AddAtIndexOutOfRangeThrowsAndKeepsTheList)
{
    java::ArrayList<int> list = listOf(3);
    EXPECT_THROW(list.add(-1, 5), java::IndexOutOfBoundsException);
    EXPECT_THROW(list.add(4, 5), java::IndexOutOfBoundsException);
    java::ArrayList<int> empty;
    EXPECT_THROW(empty.add(1, 5), java::IndexOutOfBoundsException);
    ASSERT_EQ(3, list.size());
    EXPECT_EQ(0, list.get(0));
    EXPECT_EQ(2, list.get(2));
    EXPECT_EQ(0, empty.size());
}

TEST(JavaArrayListTest, RemoveAtIndexShiftsAndChecksBounds)
{
    java::ArrayList<int> list = listOf(5); // 0 1 2 3 4
    list.remove(0L);                       // 1 2 3 4
    list.remove(2L);                       // 1 2 4
    ASSERT_EQ(3, list.size());
    EXPECT_EQ(1, list.get(0));
    EXPECT_EQ(2, list.get(1));
    EXPECT_EQ(4, list.get(2));
    EXPECT_THROW(list.remove(-1L), java::IndexOutOfBoundsException);
    EXPECT_THROW(list.remove(3L), java::IndexOutOfBoundsException);
    EXPECT_EQ(3, list.size());
}

TEST(JavaArrayListTest, RemoveElementRemovesTheFirstEqualOne)
{
    java::ArrayList<java::String> list;
    list.add("a");
    list.add("b");
    list.add("a");
    list.remove(java::String("a"));
    ASSERT_EQ(2, list.size());
    EXPECT_TRUE(list.get(0).equals("b"));
    EXPECT_TRUE(list.get(1).equals("a"));
    list.remove(java::String("missing"));
    EXPECT_EQ(2, list.size());
}

TEST(JavaArrayListTest, SetIndexOfAndContains)
{
    java::ArrayList<int> list = listOf(4);
    list.set(2, 42);
    EXPECT_EQ(2, list.indexOf(42));
    EXPECT_EQ(-1, list.indexOf(2));
    EXPECT_TRUE(list.contains(3));
    EXPECT_FALSE(list.contains(7));
}

TEST(JavaArrayListTest, ClearKeepsTheListUsable)
{
    java::ArrayList<java::String> list;
    list.add("first");
    list.add("second");
    list.clear();
    EXPECT_TRUE(list.isEmpty());
    list.add("third");
    ASSERT_EQ(1, list.size());
    EXPECT_TRUE(list.get(0).equals("third"));
}

TEST(JavaArrayListTest, OperatorBracketGivesAWritableReference)
{
    java::ArrayList<OwningItem> list;
    list.add(OwningItem(1));
    list.add(OwningItem(2));
    list.get(1).set(20);
    OwningItem &first = list.get(0);
    first.set(10);
    EXPECT_EQ(10, list.get(0).get());
    EXPECT_EQ(20, list.get(1).get());
    const java::ArrayList<OwningItem> &view = list;
    EXPECT_EQ(20, view.get(1).get());
}

TEST(JavaArrayListTest, CopiesAreIndependentForOwningElements)
{
    const int before = OwningItem::liveInstances;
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
    EXPECT_EQ(before, OwningItem::liveInstances);
}

TEST(JavaArrayListTest, MovesTransferTheStorage)
{
    java::ArrayList<java::String> source;
    source.add("x");
    source.add("y");
    java::ArrayList<java::String> moved(static_cast<java::ArrayList<java::String> &&>(source));
    EXPECT_EQ(0, source.size());
    ASSERT_EQ(2, moved.size());
    EXPECT_TRUE(moved.get(1).equals("y"));
    java::ArrayList<java::String> target;
    target.add("z");
    target = static_cast<java::ArrayList<java::String> &&>(moved);
    EXPECT_EQ(0, moved.size());
    ASSERT_EQ(2, target.size());
    EXPECT_TRUE(target.get(0).equals("x"));
    source.add("again"); // A moved-from list stays usable
    EXPECT_EQ(1, source.size());
}

TEST(JavaArrayListTest, StringElementsKeepTheirOwnCopies)
{
    java::ArrayList<java::String> list;
    java::String text("name");
    list.add(text);
    text = "changed";
    list.add(0, text);
    ASSERT_EQ(2, list.size());
    EXPECT_TRUE(list.get(0).equals("changed"));
    EXPECT_TRUE(list.get(1).equals("name"));
}

TEST(JavaArrayListTest, AddAllAppendsAndHandlesSelf)
{
    java::ArrayList<int> list = listOf(3);
    list.addAll(list);
    ASSERT_EQ(6, list.size());
    EXPECT_EQ(2, list.get(5));
    EXPECT_TRUE(list.equals(list));
}

TEST(JavaArrayListTest, SortIsStable)
{
    java::ArrayList<java::String> list;
    list.add("b1");
    list.add("a1");
    list.add("b2");
    list.add("a2");
    list.sort(OrderByKey());
    const char *expected[] = {"a1", "a2", "b1", "b2"};
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_TRUE(list.get(i).equals(expected[i]));
    }
}

TEST(JavaArrayListTest, IteratorVisitsTheElementsInOrder)
{
    java::ArrayList<int> list = listOf(5);
    java::Iterator<int> iterator = list.iterator();
    int sum = 0;
    int expected = 0;
    while ( iterator.hasNext() ) {
        int value = iterator.next();
        EXPECT_EQ(expected++, value);
        sum += value;
    }
    EXPECT_EQ(10, sum);
    EXPECT_THROW(iterator.next(), java::NoSuchElementException);
    EXPECT_THROW(iterator.remove(), java::UnsupportedOperationException);
}
