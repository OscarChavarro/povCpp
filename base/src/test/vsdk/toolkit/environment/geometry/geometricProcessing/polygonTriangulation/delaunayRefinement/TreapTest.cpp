#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_Treap.h"

class IsLess {
public:
    bool operator()(int a, int b) const { return a < b; }
};

// Compares the tree with a sorted list, after additions and removals.
TEST(TreapTest, hasTheSequenceOfASortedList)
{
    // 1. Arrange
    typedef _Treap<int>::Node Node;
    _Treap<int> tree;
    java::ArrayList<Node*> expected;
    java::Random random(7);

    // Action
    for (int step = 0; step < 3000; ++step) {
        const int operation = random.nextInt(4);
        if (operation == 0 && expected.size() > 0) {
            const long position = random.nextInt((int)expected.size());
            tree.remove(expected.get(position));
            expected.remove(position);
        }
        else if (operation == 1 && expected.size() > 0) {
            const long position = random.nextInt((int)expected.size());
            Node* node = expected.get(position);
            expected.add(position, tree.addBefore(node->value, node));
        }
        else {
            const int value = random.nextInt(50);
            long position = 0;
            while (position < expected.size() && expected.get(position)->value <= value) {
                ++position;
            }
            expected.add(position, tree.add(value, IsLess()));
        }
    }
    bool isEqual = !tree.isEmpty() && expected.size() > 0;
    Node* node = isEqual ? tree.first() : nullptr;
    for (long i = 0; i < expected.size(); ++i) {
        isEqual = isEqual && node == expected.get(i);
        node = node == nullptr ? nullptr : tree.next(node);
    }

    // Assert
    EXPECT_TRUE(isEqual && node == nullptr) << "wrong sequence";
}
