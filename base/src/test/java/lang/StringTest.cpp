#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

TEST(StringTest, CompareToAndLastIndexOf)
{
    // 1. Arrange
    java::String path("a/b/c.txt");

    // Action
    const int lastIndexOf1 = path.lastIndexOf('/');
    const int lastIndexOf2 = path.lastIndexOf('/', 2);
    const int lastIndexOf3 = path.lastIndexOf('/', -1);
    const int lastIndexOf4 = path.lastIndexOf(java::String(".txt"));
    const int lastIndexOf5 = path.lastIndexOf(java::String(".txt"), 4);

    // Assert
    EXPECT_LT(java::String("apple").compareTo(java::String("pear")), 0);
    EXPECT_GT(java::String("pear").compareTo(java::String("apple")), 0);
    EXPECT_EQ(0, java::String("fig").compareTo(java::String("fig")));
    EXPECT_LT(java::String("ab").compareTo(java::String("abc")), 0);
    EXPECT_EQ(3, lastIndexOf1);
    EXPECT_EQ(1, lastIndexOf2);
    EXPECT_EQ(-1, lastIndexOf3);
    EXPECT_EQ(5, lastIndexOf4);
    EXPECT_EQ(-1, lastIndexOf5);
}

TEST(StringTest, StringHelpersFollowJava)
{
    // 1. Arrange
    java::String text("  a\"b\\c  ");

    // Action
    const java::String trimmed = text.trim();
    const java::String replaced1 = text.replace("\\", "\\\\").replace("\"", "\\\"");
    const java::String upperCase = java::String("phong").toUpperCase();
    const java::String lowerCase = java::String("CPU").toLowerCase();
    const bool equalsIgnoreCase = java::String("GPU").equalsIgnoreCase("gpu");
    const java::String replaced2 = java::String("aa").replace("", "x");

    // Assert
    EXPECT_STREQ("a\"b\\c", trimmed.c_str());
    EXPECT_STREQ("  a\\\"b\\\\c  ",
        replaced1.c_str());
    EXPECT_STREQ("PHONG", upperCase.c_str());
    EXPECT_STREQ("cpu", lowerCase.c_str());
    EXPECT_TRUE(equalsIgnoreCase);
    EXPECT_EQ(3, java::String("abcabc").indexOf(java::String("abc"), 1));
    EXPECT_EQ(-1, java::String("abc").indexOf(java::String("x")));
    EXPECT_TRUE(java::String("file.json").endsWith(".json"));
    EXPECT_STREQ("aa", replaced2.c_str());
}

TEST(StringTest, EqualsIgnoreCaseComparesTheLettersWithoutCase)
{
    // Arrange
    const java::String name("F_SKY1");

    // Act
    const bool sameLetters = name.equalsIgnoreCase("f_sky1");
    const bool longer = name.equalsIgnoreCase("F_SKY12");
    const bool shorter = name.equalsIgnoreCase("F_SKY");
    const bool otherSymbol = java::String("[").equalsIgnoreCase("{");
    const bool empty = java::String().equalsIgnoreCase("");
    const bool emptyAndText = java::String("").equalsIgnoreCase("A");

    // Assert
    EXPECT_TRUE(sameLetters);
    EXPECT_FALSE(longer);
    EXPECT_FALSE(shorter);
    EXPECT_FALSE(otherSymbol);
    EXPECT_TRUE(empty);
    EXPECT_FALSE(emptyAndText);
    EXPECT_STREQ("mixed_case9", java::String("MiXeD_CaSe9").toLowerCase().c_str());
    EXPECT_STREQ("MIXED_CASE9", java::String("MiXeD_CaSe9").toUpperCase().c_str());
}
