#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/gui/dialog/runtime/DialogSession.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"

TEST(DialogSessionTest, IgnoresStaleAndClosedActions)
{
    // 1. Arrange
    WidgetDialog dialog;
    DialogSession session(&dialog);

    // Action
    long first = session.beginAction();
    const long begun1 = session.beginAction();
    const bool completed1 = session.completeAction(first);
    const bool completed2 = session.completeAction(first);
    long second = session.beginAction();
    session.close();
    const bool completed3 = session.completeAction(second);
    const long begun2 = session.beginAction();
    session.setDraft("serviceUrl", "ws://host");

    // Assert
    EXPECT_GT(first, 0);
    EXPECT_EQ(begun1, -1);
    EXPECT_TRUE(completed1);
    EXPECT_FALSE(completed2);
    EXPECT_FALSE(completed3);
    EXPECT_EQ(begun2, -1);
    EXPECT_STREQ(session.getDraft("serviceUrl").c_str(), "ws://host");
    EXPECT_STREQ(session.getDraft("missing").c_str(), "");

    // Action / Assert
    EXPECT_THROW(DialogSession(nullptr), java::IllegalArgumentException);
}
