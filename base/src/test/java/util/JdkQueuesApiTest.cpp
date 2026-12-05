#include <gtest/gtest.h>
#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "java/util/Iterator.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

namespace {

// Knows its own address, so that reading memory where no element was
// constructed is detected
class SelfAwareElement {
  private:
    const SelfAwareElement *self;
    int value;

  public:
    static int invalidReads;

    SelfAwareElement(): self(this), value(0) {}
    explicit SelfAwareElement(int inValue): self(this), value(inValue) {}
    SelfAwareElement(const SelfAwareElement &other): self(this), value(other.value)
    {
        check(other);
    }

    SelfAwareElement &
    operator=(const SelfAwareElement &other)
    {
        check(other);
        value = other.value;
        return *this;
    }

    int
    getValue() const
    {
        return value;
    }

    bool
    operator<(const SelfAwareElement &other) const
    {
        return value < other.value;
    }

    static void
    check(const SelfAwareElement &element)
    {
        if ( element.self != &element ) {
            invalidReads++;
        }
    }
};

int SelfAwareElement::invalidReads = 0;

}

TEST(JdkQueuesApiTest, ArrayDequeGrowsFromBothEnds)
{
    // 1. Arrange
    java::ArrayDeque<int> stack;
    java::ArrayDeque<int> deque;

    // Action / Assert
    for ( int i = 0; i < 100; i++ ) {
        stack.push(i);
        ASSERT_EQ(i + 1, stack.size());
        ASSERT_EQ(i, stack.peekFirst());
        ASSERT_EQ(0, stack.peekLast());
    }
    for ( int i = 99; i >= 0; i-- ) {
        ASSERT_EQ(i, stack.pop());
    }

    // Assert
    EXPECT_TRUE(stack.isEmpty());

    // Action
    for ( int i = 1; i <= 100; i++ ) {
        deque.addFirst(-i);
        deque.addLast(i);
    }

    // Assert
    EXPECT_EQ(200, deque.size());

    // Action / Assert
    for ( int i = 100; i >= 1; i-- ) {
        ASSERT_EQ(-i, deque.removeFirst());
        ASSERT_EQ(i, deque.removeLast());
    }

    // Assert
    EXPECT_TRUE(deque.isEmpty());
}

TEST(JdkQueuesApiTest, ArrayDequeCopiesWrappedElements)
{
    // 1. Arrange
    // After push the elements wrap around the end of the array
    java::ArrayDeque<int> original;
    original.addLast(3);
    original.push(2);
    original.push(1);

    java::ArrayDeque<int> copy(original);
    java::ArrayDeque<int> assigned;
    assigned.push(100);
    assigned = original;

    // Action
    // The copies do not share storage with the original
    original.push(0);

    // Assert
    ASSERT_EQ(3, copy.size());
    ASSERT_EQ(3, assigned.size());
    EXPECT_EQ(4, original.size());

    // Action / Assert
    for ( int i = 1; i <= 3; i++ ) {
        EXPECT_EQ(i, copy.pop());
        EXPECT_EQ(i, assigned.pop());
    }

    // Assert
    EXPECT_TRUE(copy.isEmpty());
    EXPECT_TRUE(assigned.isEmpty());

    // Action
    // The copies keep working when they grow
    java::ArrayDeque<int> empty(copy);
    for ( int i = 0; i < 100; i++ ) {
        copy.push(i);
    }
    java::ArrayDeque<int> large(copy);

    // Assert
    EXPECT_TRUE(empty.isEmpty());
    for ( int i = 99; i >= 0; i-- ) {
        ASSERT_EQ(i, large.pop());
    }
}

TEST(JdkQueuesApiTest, PriorityQueueGrowsReadingOnlyItsElements)
{
    // 1. Arrange
    SelfAwareElement::invalidReads = 0;
    java::PriorityQueue<SelfAwareElement> queue(1);

    // Action / Assert
    for ( int i = 0; i < 101; i++ ) {
        queue.add(SelfAwareElement((i * 37) % 101));
        ASSERT_EQ(i + 1, queue.size());
    }

    // Assert
    EXPECT_EQ(0, SelfAwareElement::invalidReads);

    // Action / Assert
    for ( int i = 0; i < 101; i++ ) {
        ASSERT_EQ(i, queue.poll().getValue());
    }

    // Assert
    EXPECT_EQ(0, queue.size());
}

TEST(JdkQueuesApiTest, ArrayDequeAndPriorityQueueIterators)
{
    // 1. Arrange
    java::ArrayDeque<int> deque;
    deque.addLast(2);
    deque.addFirst(1);
    deque.addLast(3);
    int expected = 1;
    java::PriorityQueue<int> queue;
    queue.add(5);
    queue.add(1);
    queue.add(3);
    java::Iterator<int> queueIterator = queue.iterator();
    int sum = 0;
    int count = 0;

    // Action
    java::Iterator<int> dequeIterator = deque.iterator();
    while ( queueIterator.hasNext() ) {
        sum += queueIterator.next();
        count++;
    }
    const int peeked = queue.peek();

    // Action / Assert
    while ( dequeIterator.hasNext() ) {
        EXPECT_EQ(expected++, dequeIterator.next());
    }

    // Assert
    EXPECT_EQ(4, expected);
    EXPECT_EQ(3, count);
    EXPECT_EQ(9, sum);
    EXPECT_EQ(1, peeked);
}
