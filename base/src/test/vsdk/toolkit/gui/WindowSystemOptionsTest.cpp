#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"

TEST(WindowSystemOptionsTest, DefaultsComeFromTheProgram) {
    // Arrange
    WindowSystemOptions window(800, 600, "Example", false);
    CommandLineParser parser("example", "");
    parser.addGroup(window);
    java::ArrayList<java::String> arguments;

    // Act
    const CommandLineParseResult result = parser.parse(arguments);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_FALSE(window.isGeometryGiven());
    EXPECT_EQ(window.getGeometry().resolveWidth(1), 800);
    EXPECT_EQ(window.getGeometry().resolveHeight(1), 600);
    EXPECT_FALSE(window.getGeometry().isPositionGiven());
    EXPECT_STREQ(window.getTitle().c_str(), "Example");
    EXPECT_FALSE(window.isIconic());
    EXPECT_FALSE(window.isDisplayGiven());
    EXPECT_FALSE(window.hasFontOption());
}

TEST(WindowSystemOptionsTest, SingleDashOptionsAreParsed) {
    // Arrange
    WindowSystemOptions window(800, 600, "Example", true);
    CommandLineParser parser("example", "");
    parser.addGroup(window);
    java::ArrayList<java::String> arguments;
    const char *texts[] = {"-geometry", "400x300+50+60", "-title", "test", "-iconic", "-display", ":3", "-fn",
        "fixed"};
    for ( int i = 0; i < 9; i++ ) {
        arguments.add(java::String(texts[i]));
    }

    // Act
    const CommandLineParseResult result = parser.parse(arguments);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(window.getGeometry().getWidth(), 400);
    EXPECT_EQ(window.getGeometry().getY(), 60);
    EXPECT_STREQ(window.getTitle().c_str(), "test");
    EXPECT_TRUE(window.isTitleGiven());
    EXPECT_TRUE(window.isIconic());
    EXPECT_STREQ(window.getDisplayName().c_str(), ":3");
    EXPECT_TRUE(window.isFontGiven());
    EXPECT_STREQ(window.getFontName().c_str(), "fixed");
}

TEST(WindowSystemOptionsTest, PartialGeometryKeepsTheDefaultSize) {
    // Arrange
    WindowSystemOptions window(800, 600, "Example", false);
    CommandLineParser parser("example", "");
    parser.addGroup(window);
    java::ArrayList<java::String> arguments;
    arguments.add(java::String("-geometry"));
    arguments.add(java::String("x200-0+0"));

    // Act
    parser.parse(arguments);

    // Assert
    EXPECT_EQ(window.getWindowWidth(), 800);
    EXPECT_EQ(window.getWindowHeight(), 200);
    EXPECT_TRUE(window.getGeometry().isXNegative());
}

TEST(WindowSystemOptionsTest, NoDefaultSize) {
    // Arrange: the program sizes its window itself
    WindowSystemOptions window(0, 0, "Example", true);
    CommandLineParser parser("example", "");
    parser.addGroup(window);
    java::ArrayList<java::String> arguments;

    // Act
    parser.parse(arguments);

    // Assert
    EXPECT_FALSE(window.getGeometry().isWidthGiven());
    EXPECT_EQ(window.getWindowWidth(), 0);
}

TEST(WindowSystemOptionsTest, FontOnlyWhenOffered) {
    // Arrange
    WindowSystemOptions window(800, 600, "Example", false);
    CommandLineParser parser("example", "");
    parser.addGroup(window);
    java::ArrayList<java::String> arguments;
    arguments.add(java::String("-fn"));
    arguments.add(java::String("fixed"));

    // Act
    const CommandLineParseResult result = parser.parse(arguments);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::ERROR_FOUND);
}

TEST(WindowSystemOptionsTest, BadGeometryIsAnError) {
    // Arrange
    WindowSystemOptions window(800, 600, "Example", false);
    CommandLineParser parser("example", "");
    parser.addGroup(window);
    java::ArrayList<java::String> arguments;
    arguments.add(java::String("-geometry"));
    arguments.add(java::String("big"));

    // Act
    const CommandLineParseResult result = parser.parse(arguments);

    // Assert
    ASSERT_EQ(result.getStatus(), CommandLineParseResult::ERROR_FOUND);
    EXPECT_STREQ(result.getDiagnostics().getMessage(0).c_str(),
        "option '-geometry': 'big' is not a geometry (WIDTHxHEIGHT+X+Y, any part may be missing)");
}

TEST(WindowSystemOptionsTest, PassedToTheToolkitWhenItReadsThem) {
    // Arrange: an Xt program
    WindowSystemOptions window(800, 600, "Example", true);
    window.setPassedToToolkit(true);
    CommandLineParser parser("example", "");
    parser.setUnknownOptionPolicy(CommandLineParser::KEEP_UNKNOWN_OPTIONS);
    parser.addGroup(window);
    char arg0[] = "example";
    char arg1[] = "-geometry";
    char arg2[] = "400x300";
    char arg3[] = "-iconic";
    char arg4[] = "-bg";
    char arg5[] = "red";
    char *argv[] = {arg0, arg1, arg2, arg3, arg4, arg5, nullptr};
    int argc = 6;

    // Act
    const CommandLineParseResult result = parser.parse(argc, argv);
    result.writeRemainingArguments(&argc, argv);

    // Assert: validated and recorded, and still there for Xt
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(window.getGeometry().getWidth(), 400);
    ASSERT_EQ(argc, 6);
    EXPECT_STREQ(argv[1], "-geometry");
    EXPECT_STREQ(argv[2], "400x300");
    EXPECT_STREQ(argv[3], "-iconic");
    EXPECT_STREQ(argv[4], "-bg");
    EXPECT_STREQ(argv[5], "red");
}
