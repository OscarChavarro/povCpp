#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/Callable.h"
#include "java/util/concurrent/ExecutorService.h"
#include "java/util/concurrent/Executors.h"
#include "java/util/concurrent/Future.h"
#include "vsdk/toolkit/common/dataStructures/ArrayLinkable.h"
#include "vsdk/toolkit/common/dataStructures/CircularArrayList.h"

/*
Direct coverage for the array-backed circular list that backs every face,
loop, edge, vertex and half-edge collection of PolyhedralBoundedSolid. The
first cases are the ones of the linked list it replaced, unchanged: the
order of elements and the preconditions are the same.

Traceability: this container replaces the intrusive nxt/prv pointers of
[MANT1988] Ch. 10.2-10.3 and the list procedures of Ch. 11.2 (addlist,
dellist). The cases marked "hidden defect" were found by the Fable 5.2
kernel analysis (doc/polyhedralBoundedSolidDevelopment/Fable5.2Analysis.md,
defects L-01 to L-03).
C++ counterpart of Java's `CircularArrayListTest`.
*/
namespace {

class Item : public ArrayLinkable
{
private:
    const void* listOwner;
    int listIndex;

public:
    Item() : listOwner(nullptr), listIndex(-1) {}

    virtual const void* getListOwner() const
    {
        return listOwner;
    }

    virtual int getListIndex() const
    {
        return listIndex;
    }

    virtual void setListSlot(const void* owner, int index)
    {
        listOwner = owner;
        listIndex = index;
    }
};

typedef CircularArrayList<java::String> StringList;

void abc(StringList& list)
{
    list.add("a");
    list.add("b");
    list.add("c");
}

void assertHandles(CircularArrayList<Item*>& list)
{
    for ( int i = 0; i < list.size(); i++ ) {
        Item* item = list.get(i);
        EXPECT_EQ((const void*)&list, item->getListOwner());
        EXPECT_EQ(i, item->getListIndex());
        EXPECT_EQ(i, list.indexOf(item));
        EXPECT_EQ(list.get((i + 1) % list.size()), list.nextOf(item));
    }
}

const int SHARED_ITEMS = 2000;

class SharedListReader : public java::Callable<int>
{
private:
    CircularArrayList<Item*>* list;
    Item** items;
    int stride;

public:
    SharedListReader(CircularArrayList<Item*>* list, Item** items,
        int stride) : list(list), items(items), stride(stride) {}

    virtual int call()
    {
        int mismatches = 0;
        for ( int round = 0; round < 50; round++ ) {
            for ( int i = 0; i < SHARED_ITEMS; i += stride ) {
                if ( list->get(i) != items[i] ) mismatches++;
                if ( list->nextOf(items[i]) !=
                     items[(i + 1) % SHARED_ITEMS] ) mismatches++;
                if ( list->get(SHARED_ITEMS - 1 - i) !=
                     items[SHARED_ITEMS - 1 - i] ) mismatches++;
            }
        }
        return mismatches;
    }
};

}

TEST(CircularArrayListTest, ThreeElementsTraversedOrderAndNeighborsAreCircular) {
    // 1. Arrange
    StringList list;
    abc(list);

    // Action
    const java::String nextOf = list.nextOf("c");
    const java::String previousOf = list.previousOf("a");

    // Assert
    EXPECT_EQ(3, list.size());
    EXPECT_TRUE(list.get(0).equals("a"));
    EXPECT_TRUE(list.get(2).equals("c"));
    EXPECT_TRUE(nextOf.equals("a"));
    EXPECT_TRUE(previousOf.equals("c"));
}

TEST(CircularArrayListTest, InsertBeforeHeadMakesNewElementTheHead) {
    // 1. Arrange
    StringList list;
    abc(list);

    list.insertBefore("x", "a");

    // Action
    const java::String nextOf = list.nextOf("x");
    const java::String previousOf = list.previousOf("x");

    // Assert
    EXPECT_EQ(4, list.size());
    EXPECT_TRUE(list.get(0).equals("x"));
    EXPECT_TRUE(nextOf.equals("a"));
    EXPECT_TRUE(previousOf.equals("c"));
}

TEST(CircularArrayListTest, ReverseMirrorsOrder) {
    // 1. Arrange
    StringList list;
    abc(list);

    // Action
    list.reverse();

    // Assert
    EXPECT_TRUE(list.get(0).equals("c"));
    EXPECT_TRUE(list.get(1).equals("b"));
    EXPECT_TRUE(list.get(2).equals("a"));
}

/*
Defect L-01 (fixed): removeElemAtWindow() leaves `head` pointing at the
removed node when the list becomes empty, so the next add() links the new
element behind a stale node and get(0) resurrects the removed element.
This is exactly the sequence lkev() performs when it kills the last edge
of a loop (unlist both half-edges, then re-add the surviving one).
*/
TEST(CircularArrayListTest, ListEmptiedByRemoveThenAddShowsOnlyNewElement) {
    // 1. Arrange
    StringList list;
    list.add("a");

    // Action
    list.remove(0);
    list.add("b");

    // Assert
    EXPECT_EQ(1, list.size());
    EXPECT_TRUE(list.get(0).equals("b"));

    // Action
    const java::String nextOf = list.nextOf("b");

    // Assert
    EXPECT_TRUE(nextOf.equals("b"));

    // Action
    const java::String previousOf = list.previousOf("b");

    // Assert
    EXPECT_TRUE(previousOf.equals("b"));
}

/*
Defect L-01 (fixed, continued): after the stale-head corruption the ring
holds a phantom node, so neighbor queries disagree with indexed access.
*/
TEST(CircularArrayListTest, ListEmptiedByRemoveThenAddAndInsertBeforeNeighborsMatchIndexOrder) {
    // 1. Arrange
    StringList list;
    list.add("a");

    // Action
    list.remove(0);
    list.add("b");
    list.insertBefore("c", "b");

    // Assert
    EXPECT_EQ(2, list.size());
    EXPECT_TRUE(list.get(0).equals("c"));
    EXPECT_TRUE(list.get(1).equals("b"));

    // Action
    const java::String nextOf1 = list.nextOf("c");

    // Assert
    EXPECT_TRUE(nextOf1.equals("b"));

    // Action
    const java::String nextOf2 = list.nextOf("b");

    // Assert
    EXPECT_TRUE(nextOf2.equals("c"));
}

/*
Defect L-02 (fixed): remove(index) with an out-of-range index used to
delete whatever element the window was left on by an unrelated earlier
call. It is now a hard error that leaves the list unchanged.
*/
TEST(CircularArrayListTest, RemoveWithInvalidIndexFailsAndRemovesNothing) {
    // 1. Arrange
    StringList list;
    abc(list);

    // Action
    list.locateWindowAtElem("b");

    // Action / Assert
    EXPECT_THROW(list.remove(7), java::IndexOutOfBoundsException);

    // Assert
    EXPECT_EQ(3, list.size());
    EXPECT_TRUE(list.get(1).equals("b"));
}

/*
Defect L-03 (fixed): insertBefore(newElem, pivot) with a pivot that is
not in the list used to insert at the head silently. It is now a hard
error that leaves the list unchanged. Euler operators rely on this call
(addhe) to place new half-edges, so a wrong pivot corrupts a loop without
any diagnostic.
*/
TEST(CircularArrayListTest, InsertBeforeMissingPivotFailsAndListIsNotModified) {
    // 1. Arrange
    StringList list;
    abc(list);

    // Action / Assert
    EXPECT_THROW(list.insertBefore("x", "not-in-list"),
        java::IllegalArgumentException);

    // Assert
    EXPECT_EQ(3, list.size());
    EXPECT_TRUE(list.get(0).equals("a"));
}

TEST(CircularArrayListTest, LinkableElementsReorderedAndRemovedKeepNeighborsConsistent) {
    // 1. Arrange
    CircularArrayList<Item*> list;
    Item a;
    Item b;
    Item c;
    list.add(&a);
    list.add(&b);
    list.add(&c);
    CircularArrayList<Item*> other;
    other.add(&a);

    // Action
    list.reverse();
    Item* nextOf1 = list.nextOf(&c);
    Item* previousOf = list.previousOf(&c);
    list.swapElements(&a, &c);
    Item* nextOf2 = list.nextOf(&a);
    Item* nextOf3 = other.nextOf(&a);
    other.clear();

    // Assert
    EXPECT_EQ(&b, nextOf1);
    EXPECT_EQ(&a, previousOf);
    EXPECT_EQ(&a, list.get(0));
    EXPECT_EQ(&b, nextOf2);

    // Action
    list.locateWindowAtElem(&b);
    list.removeElemAtWindow();
    Item* nextOf4 = list.nextOf(&a);
    Item* nextOf5 = list.nextOf(&c);
    Item* nextOf6 = list.nextOf(&a);

    // Assert
    EXPECT_FALSE(list.contains(&b));
    EXPECT_EQ(nullptr, b.getListOwner());
    EXPECT_EQ(&c, nextOf4);
    EXPECT_EQ(&a, nextOf5);
    EXPECT_EQ(&c, nextOf6) << "falls back to a scan";
    EXPECT_EQ(&a, nextOf3);

    list.clear();
}

/*
Reading does not write: two index loops interleaved over the same list
(the pattern of every "all pairs" pass of the kernel) see every pair,
and several threads reading at once see the same elements.
*/
TEST(CircularArrayListTest, SharedListReadFromSeveralThreadsGivesEveryReaderTheSameOrder) {
    // 1. Arrange
    CircularArrayList<Item*> list;
    Item* items[SHARED_ITEMS];
    for ( int i = 0; i < SHARED_ITEMS; i++ ) {
        items[i] = new Item();
        list.add(items[i]);
    }
    java::ExecutorService* pool = java::Executors::newFixedThreadPool(8);
    java::ArrayList<java::Future<int> > results;

    // Action
    for ( int t = 0; t < 8; t++ ) {
        const int stride = t + 1;
        results.add(pool->submit(new SharedListReader(&list, items, stride)));
    }

    // Assert
    for ( long r = 0; r < results.size(); r++ ) {
        EXPECT_EQ(0, results.get(r).get());
    }

    pool->shutdownNow();
    delete pool;
    list.clear();
    for ( int i = 0; i < SHARED_ITEMS; i++ ) {
        delete items[i];
    }
}

TEST(CircularArrayListTest, LinkableElementsEveryKindOfEditKeepsHandlesMatchingIndexes) {
    // 1. Arrange
    CircularArrayList<Item*> list;
    Item items[40];

    // Action
    for ( int i = 0; i < 20; i++ ) list.add(&items[i]);

    // Assert
    assertHandles(list);

    // Action
    for ( int i = 20; i < 30; i++ ) list.insertBefore(&items[i], &items[i - 20]);

    // Assert
    assertHandles(list);

    // Action
    for ( int i = 30; i < 40; i++ ) list.push(&items[i]);

    // Assert
    assertHandles(list);

    // Action
    list.remove(0);
    list.remove(list.size() - 1);
    list.remove(7);

    // Assert
    assertHandles(list);

    // Action
    list.locateWindowAtElem(&items[5]);
    list.removeElemAtWindow();

    // Assert
    EXPECT_EQ(nullptr, items[5].getListOwner());
    assertHandles(list);

    // Action
    list.swapElements(&items[1], &items[25]);
    list.reverse();

    // Assert
    assertHandles(list);

    // Action
    list.clear();

    // Assert
    EXPECT_EQ(0, list.size());
    for ( int i = 0; i < 40; i++ ) {
        EXPECT_EQ(nullptr, items[i].getListOwner());
    }
}

TEST(CircularArrayListTest, CursorIteratedBothWaysWrapsAround) {
    // 1. Arrange
    StringList list;
    abc(list);

    // Action
    const java::String nextItem1 = list.next();
    const java::String nextItem2 = list.next();
    const java::String nextItem3 = list.next();
    const java::String nextItem4 = list.next();
    list.locateWindowAtIndex(0);
    const java::String previous1 = list.previous();
    const java::String previous2 = list.previous();

    // Assert
    EXPECT_TRUE(nextItem1.equals("a"));
    EXPECT_TRUE(nextItem2.equals("b"));
    EXPECT_TRUE(nextItem3.equals("c"));
    EXPECT_TRUE(nextItem4.equals("a"));
    EXPECT_TRUE(previous1.equals("a"));
    EXPECT_TRUE(previous2.equals("c"));
    EXPECT_TRUE(list.getWindow().equals("b"));

    // Action
    list.push("z");

    // Assert
    EXPECT_TRUE(list.get(0).equals("z"));
    EXPECT_TRUE(list.getWindow().equals("a"));
}
