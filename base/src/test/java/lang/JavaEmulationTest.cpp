#include <gtest/gtest.h>
#include "java/lang/StringBuilder.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"

TEST(JavaEmulationTest, ArrayListAddAllTellsWhetherTheListChanged)
{
    // 1. Arrange
    java::ArrayList<int> list;
    java::ArrayList<int> empty;
    java::ArrayList<int> other;
    other.add(1);

    // Action
    const bool emptyAdded = list.addAll(empty);
    const bool otherAdded = list.addAll(other);
    const bool selfAdded = list.addAll(list);

    // Assert
    EXPECT_FALSE(emptyAdded);
    EXPECT_TRUE(otherAdded);
    EXPECT_TRUE(selfAdded);
    EXPECT_EQ(2, list.size());
}

TEST(JavaEmulationTest, ConcurrentLinkedQueueAddReturnsTrue)
{
    // 1. Arrange
    java::ConcurrentLinkedQueue<int> queue;

    // Action
    const bool added = queue.add(1);

    // Assert
    EXPECT_TRUE(added);
}

TEST(JavaEmulationTest, SystemSetPropertyReturnsThePreviousValue)
{
    // Action
    const java::String beforeFirst = java::System::setProperty("vitral.test.previous", "a");
    const java::String beforeSecond = java::System::setProperty("vitral.test.previous", "b");

    // Assert
    EXPECT_STREQ("", beforeFirst.c_str());
    EXPECT_STREQ("a", beforeSecond.c_str());
    EXPECT_STREQ("b", java::System::getProperty("vitral.test.previous").c_str());
}

TEST(JavaEmulationTest, StringBuilderAppendsAPartOfTheCharacters)
{
    // 1. Arrange
    java::StringBuilder sb;

    // Action
    const java::StringBuilder& appended = sb.append("abcdef", 2, 2);

    // Assert
    EXPECT_STREQ("cd", appended.toString().c_str());
}
