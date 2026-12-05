#include <gtest/gtest.h>
#include "java/lang/IllegalStateException.h"
#include "java/util/ArrayList.txx"
#include "java/util/regex/Matcher.h"
#include "java/util/regex/Pattern.h"

using java::util::regex::Matcher;
using java::util::regex::Pattern;

TEST(PatternTest, PatternFindsSuccessiveMatchesAndGroups)
{
    // 1. Arrange
    Pattern pattern = Pattern::compile("\"" + Pattern::quote("x.y") +
        "\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?)");
    Matcher matcher = pattern.matcher(
        "{\"xzy\":9,\"x.y\" : -1.5,\"x.y\":2}");

    // Action
    const bool found1 = matcher.find();

    // Assert
    ASSERT_TRUE(found1);

    // Action
    const java::String group1 = matcher.group(1);
    const int groupCount = matcher.groupCount();
    const bool found2 = matcher.find();

    // Assert
    EXPECT_STREQ("-1.5", group1.c_str());
    EXPECT_EQ(1, groupCount);
    ASSERT_TRUE(found2);

    // Action
    const java::String group2 = matcher.group(1);
    const bool found3 = matcher.find();

    // Assert
    EXPECT_STREQ("2", group2.c_str());
    EXPECT_FALSE(found3);

    // Action / Assert
    EXPECT_THROW(matcher.group(1), java::IllegalStateException);
}

TEST(PatternTest, PatternMatchesEscapedJsonStrings)
{
    // 1. Arrange
    Matcher matcher = Pattern::compile(
        "\"name\"\\s*:\\s*\"((?:\\\\.|[^\"])*)\"").matcher(
        "{\"name\":\"a \\\"quoted\\\" text\"}");

    // Action
    const bool found = matcher.find();

    // Assert
    ASSERT_TRUE(found);

    // Action
    const java::String group = matcher.group(1);

    // Assert
    EXPECT_STREQ("a \\\"quoted\\\" text", group.c_str());

    // Action
    const int start = matcher.start();

    // Assert
    EXPECT_EQ(1, start);

    // Action
    const bool matched1 = Pattern::compile("[a-z]+").matcher("abc").matches();

    // Assert
    EXPECT_TRUE(matched1);

    // Action
    const bool matched2 = Pattern::compile("[a-z]+").matcher("ab1").matches();

    // Assert
    EXPECT_FALSE(matched2);
}
