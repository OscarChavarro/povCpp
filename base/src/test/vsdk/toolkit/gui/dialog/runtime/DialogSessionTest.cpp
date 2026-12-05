#include <gtest/gtest.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/gui/dialog/runtime/DialogSession.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/dialog/runtime/DialogSessionTest.java`.
A session runs one action at a time: the completion of an action that is not
the last one begun, or of one begun before the session was closed, is
ignored. A missing draft is the empty string here (null in Java).
*/
TEST(DialogSessionTest, given_session_when_beginningAndCompletingActions_then_ignoresStaleAndClosedOnes)
{
    // 1. Arrange
    WidgetDialog dialog;
    DialogSession session(&dialog);

    // Action
    long first = session.beginAction();
    const long begun1 = session.beginAction();
    const bool busy = session.isBusy();
    const bool completed1 = session.completeAction(first);
    const bool completed2 = session.completeAction(first);
    long second = session.beginAction();
    session.close();
    const bool completed3 = session.completeAction(second);
    const long begun2 = session.beginAction();
    session.setDraft("serviceUrl", "ws://host");

    // Assert
    EXPECT_EQ(session.getDefinition(), &dialog);
    EXPECT_GT(first, 0);
    EXPECT_EQ(begun1, -1);
    EXPECT_TRUE(busy);
    EXPECT_TRUE(completed1);
    EXPECT_FALSE(completed2);
    EXPECT_GT(second, first);
    EXPECT_FALSE(completed3);
    EXPECT_EQ(begun2, -1);
    EXPECT_FALSE(session.isOpen());
    EXPECT_FALSE(session.isBusy());
    EXPECT_STREQ(session.getDraft("serviceUrl").c_str(), "ws://host");
    EXPECT_STREQ(session.getDraft("missing").c_str(), "");
}

TEST(DialogSessionTest, given_noDefinition_when_creatingASession_then_rejectsIt)
{
    // 1. Arrange / Action / Assert
    EXPECT_THROW(DialogSession(nullptr), java::IllegalArgumentException);
}
