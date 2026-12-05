#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgSegmentClassification.txx"

TEST(CsgSegmentClassificationTest, MergesLeafSegmentsByTableThree) {
    // 1. Arrange
    // Left solid [1,3], right solid [2,4]; payloads name the events.
    CsgSegmentClassification<int> left(false, 2), right(false, 2);
    left.append(1, 10); left.append(3, 11);
    right.append(2, 20); right.append(4, 21);
    ASSERT_TRUE(left.getEvents().get(0).isEntering());
    ASSERT_FALSE(left.getEvents().get(1).isEntering());

    // Action
    const CsgSegmentClassification<int> u =
        CsgSegmentClassification<int>::merge(left, right, CsgOperation::UNION);
    const CsgSegmentClassification<int> i =
        CsgSegmentClassification<int>::merge(left, right, CsgOperation::INTERSECTION);
    const CsgSegmentClassification<int> d =
        CsgSegmentClassification<int>::merge(left, right, CsgOperation::DIFFERENCE);

    // Assert
    ASSERT_EQ(2, u.getEvents().size());
    EXPECT_EQ(10, u.getEvents().get(0).getPayload());
    EXPECT_EQ(21, u.getEvents().get(1).getPayload());
    ASSERT_EQ(2, i.getEvents().size());
    EXPECT_EQ(20, i.getEvents().get(0).getPayload());
    EXPECT_EQ(11, i.getEvents().get(1).getPayload());
    ASSERT_EQ(2, d.getEvents().size());
    EXPECT_EQ(10, d.getEvents().get(0).getPayload());
    EXPECT_TRUE(d.getEvents().get(0).isEntering());
    EXPECT_EQ(20, d.getEvents().get(1).getPayload());
    EXPECT_FALSE(d.getEvents().get(1).isEntering());
    EXPECT_FALSE(d.isInitialInside());
}

TEST(CsgSegmentClassificationTest, InitialStateAndTiesTakeTheLeftEvent) {
    // 1. Arrange
    // A ray starting inside the left solid, leaving it where the right one ends.
    CsgSegmentClassification<int> left(true, 1), right(true, 1);
    left.append(2, 1); right.append(2, 2);

    // Action
    const CsgSegmentClassification<int> u =
        CsgSegmentClassification<int>::merge(left, right, CsgOperation::UNION);
    const CsgSegmentClassification<int> i =
        CsgSegmentClassification<int>::merge(left, right, CsgOperation::INTERSECTION);

    // Assert
    EXPECT_TRUE(u.isInitialInside());
    ASSERT_EQ(1, u.getEvents().size());
    EXPECT_EQ(2, u.getEvents().get(0).getPayload());
    ASSERT_EQ(1, i.getEvents().size());
    EXPECT_EQ(1, i.getEvents().get(0).getPayload());
}
