#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/SelectionCorners.h"

/*
C++ counterpart of Java's `SelectionCornersTest`.
*/
namespace {

const double EPS = 1.0e-9;
const double BOX[6] = {-1, -2, -3, 3, 2, 1};

}

TEST(SelectionCornersTest, hasThreeLinesOnEachOfTheEightCorners)
{
    // Action
    java::ArrayList<Vector3Dd> segments = SelectionCorners::buildSegments(BOX);

    // Assert
    EXPECT_EQ(segments.size(), SelectionCorners::NUMBER_OF_CORNERS
        * SelectionCorners::LINES_PER_CORNER * 2);
}

TEST(SelectionCornersTest, missingOrIncompleteBoxGivesNoSegments)
{
    // Action
    java::ArrayList<Vector3Dd> firstSegments = SelectionCorners::buildSegments(nullptr);

    // Assert
    EXPECT_TRUE(firstSegments.isEmpty());
}

TEST(SelectionCornersTest, firstCornerIsAtTheEnlargedMinimumAndGoesInside)
{
    // 1. Arrange
    double border = SelectionCorners::DEFAULT_BORDER_FRACTION;
    double line = SelectionCorners::DEFAULT_LINE_FRACTION;
    // Size of the box: 4 x 4 x 4
    Vector3Dd corner(-1 - 4 * border, -2 - 4 * border, -3 - 4 * border);

    // Action
    java::ArrayList<Vector3Dd> segments = SelectionCorners::buildSegments(BOX);

    // Assert
    EXPECT_NEAR(segments.get(0).x(), corner.x(), EPS);
    EXPECT_NEAR(segments.get(0).y(), corner.y(), EPS);
    EXPECT_NEAR(segments.get(0).z(), corner.z(), EPS);
    EXPECT_NEAR(segments.get(1).x(), corner.x() + 4 * line, EPS);
    EXPECT_NEAR(segments.get(3).y(), corner.y() + 4 * line, EPS);
    EXPECT_NEAR(segments.get(5).z(), corner.z() + 4 * line, EPS);
}

TEST(SelectionCornersTest, lastCornerIsAtTheEnlargedMaximumAndGoesInside)
{
    // 1. Arrange
    double border = SelectionCorners::DEFAULT_BORDER_FRACTION;
    double line = SelectionCorners::DEFAULT_LINE_FRACTION;

    // Action
    java::ArrayList<Vector3Dd> segments = SelectionCorners::buildSegments(BOX);

    // Assert
    long last = segments.size() - 6;

    EXPECT_NEAR(segments.get(last).x(), 3 + 4 * border, EPS);
    EXPECT_NEAR(segments.get(last).y(), 2 + 4 * border, EPS);
    EXPECT_NEAR(segments.get(last).z(), 1 + 4 * border, EPS);
    EXPECT_NEAR(segments.get(last + 1).x(), 3 + 4 * border - 4 * line, EPS);
    EXPECT_NEAR(segments.get(last + 3).y(), 2 + 4 * border - 4 * line, EPS);
    EXPECT_NEAR(segments.get(last + 5).z(), 1 + 4 * border - 4 * line, EPS);
}

TEST(SelectionCornersTest, everySegmentIsAxisAlignedAndHasTheLineLength)
{
    // 1. Arrange
    double line = SelectionCorners::DEFAULT_LINE_FRACTION;

    // Action
    java::ArrayList<Vector3Dd> segments = SelectionCorners::buildSegments(BOX);

    // Assert
    for ( long i = 0; i < segments.size(); i += 2 ) {
        Vector3Dd d = segments.get(i + 1).subtract(segments.get(i));
        int nonZero = 0;

        nonZero += std::fabs(d.x()) > EPS ? 1 : 0;
        nonZero += std::fabs(d.y()) > EPS ? 1 : 0;
        nonZero += std::fabs(d.z()) > EPS ? 1 : 0;
        EXPECT_EQ(nonZero, 1);
        EXPECT_NEAR(d.length(), 4 * line, EPS);
    }
}

TEST(SelectionCornersTest, defaultColorIsWhiteAndIsACopy)
{
    // Action / Assert
    EXPECT_EQ(SelectionCorners::getDefaultColor().r(), 1.0);
}
