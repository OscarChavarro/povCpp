#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.h"

/**
C++ port of
`java/base/src/test/vsdk/toolkit/gui/visualAnalytics/VisualVariableSetTest.java`.
The container of the variables shown by a visual analytics widget.
*/

TEST(VisualVariableSetTest, given_newSet_when_addingVariables_then_keepsThemInOrder)
{
    // 1. Arrange
    VisualVariableSet set;
    VisualDoubleVariable* first = new VisualDoubleVariable();
    VisualDoubleVariable* second = new VisualDoubleVariable();

    // Action
    bool wasEmpty = set.getDoubles().isEmpty();
    set.getDoubles().add(first);
    set.getDoubles().add(second);

    // Assert
    EXPECT_TRUE(wasEmpty);
    EXPECT_EQ(set.getDoubles().size(), 2);
    EXPECT_EQ(set.getDoubles().get(0), first);
    EXPECT_EQ(set.getDoubles().get(1), second);
}
