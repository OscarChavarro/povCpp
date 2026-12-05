#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgMembershipRule.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSegmentClassification.txx"

TEST(CsgMembershipRuleTest, FoldStopsOnlyWhenLaterOperandsCannotChangeIt) {
    // 1. Arrange
    const CsgOperation operations[] = { CsgOperation::UNION, CsgOperation::INTERSECTION,
        CsgOperation::DIFFERENCE };

    // Action / Assert
    for ( int k = 0; k < 3; k++ ) {
        for ( int accumulated = 0; accumulated < 2; accumulated++ ) {
            const bool value = accumulated == 1;
            const bool unchanged = CsgMembershipRule::combine(operations[k], value, false) == value &&
                CsgMembershipRule::combine(operations[k], value, true) == value;
            EXPECT_EQ(CsgMembershipRule::isDecided(operations[k], value), unchanged);
        }
    }
}
