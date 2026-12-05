#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"

namespace {

// Deterministic pseudo random numbers in [0, 1) (no platform rand()).
class TriangleAccelerationTestRandom {
  private:
    unsigned long state;
  public:
    explicit TriangleAccelerationTestRandom(unsigned long seed) : state(seed) {}
    double next()
    {
        state = (state * 1103515245UL + 12345UL) & 0x7fffffffUL;
        return (double)state / 2147483648.0;
    }
};

}

TEST(BinnedSahHierarchyTest, MaximumLeafSizeIsHonored) {
    // 1. Arrange
    java::ArrayList<double> boxes;
    TriangleAccelerationTestRandom random(5);
    BinnedSahHierarchy byDefault;
    BinnedSahHierarchy explicitDefault;
    for (int i = 0; i < 500; i++) {
        const double x = random.next() * 10, y = random.next() * 10, z = random.next() * 10;
        boxes.add(x); boxes.add(y); boxes.add(z);
        boxes.add(x + 0.1); boxes.add(y + 0.1); boxes.add(z + 0.1);
    }

    // Action
    byDefault.build(boxes);
    explicitDefault.build(boxes, BinnedSahHierarchy::DEFAULT_MAXIMUM_LEAF_SIZE);

    // Assert
    EXPECT_EQ(byDefault.getNodeCount(), explicitDefault.getNodeCount());

    // Action / Assert
    for (int leafSize = 1; leafSize <= 8; leafSize *= 2) {
        BinnedSahHierarchy hierarchy;
        hierarchy.build(boxes, leafSize);
        int largest = 0;
        for (long int i = 0; i < hierarchy.getNodeCount(); i++) {
            if (hierarchy.getCount((int)i) > largest) largest = hierarchy.getCount((int)i);
        }
        EXPECT_LE(largest, 2 * leafSize) << leafSize;
        if (leafSize == 1) {
            EXPECT_EQ(1, largest);
            EXPECT_EQ(2L * 500 - 1, hierarchy.getNodeCount());
        }
    }
}
