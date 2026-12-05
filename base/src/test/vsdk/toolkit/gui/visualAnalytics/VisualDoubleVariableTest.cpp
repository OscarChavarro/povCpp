#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariable.h"

/**
C++ port of
`java/base/src/test/vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariableTest.java`.
A named value of the visual analytics widgets.

C++ port note: an empty name or description stands for Java's null one.
*/

TEST(VisualDoubleVariableTest, given_newVariable_when_created_then_hasNoNameAndIsZero)
{
    // Action
    VisualDoubleVariable variable;

    // Assert
    EXPECT_TRUE(variable.getName().isEmpty());
    EXPECT_TRUE(variable.getDescription().isEmpty());
    EXPECT_EQ(variable.getCurrentValue(), 0.0);
}

TEST(VisualDoubleVariableTest, given_changedVariable_when_readingIt_then_givesTheNewValues)
{
    // 1. Arrange
    VisualDoubleVariable variable;

    // Action
    variable.setName("Water");
    variable.setDescription("Water consumption");
    variable.setCurrentValue(0.75);

    // Assert
    EXPECT_STREQ(variable.getName().c_str(), "Water");
    EXPECT_STREQ(variable.getDescription().c_str(), "Water consumption");
    EXPECT_EQ(variable.getCurrentValue(), 0.75);
}
