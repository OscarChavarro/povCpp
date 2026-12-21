#include <cstdio>

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineHelpFormatter.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineSampleOptions.h"

namespace {

/**
The golden texts are shared by the ports of VITRAL: every port must write
them byte for byte (doc/commandLineOptions.md)
*/
java::String
readGolden(const char *name) {
    const java::String path = java::String(VITRAL_REPOSITORY_ROOT) + "/etc/commandLineOptions/" + name;
    FILE *file = fopen(path.c_str(), "rb");
    if ( file == nullptr ) {
        ADD_FAILURE() << "missing golden file " << path.c_str();
        return java::String("");
    }
    java::StringBuilder text;
    int c;
    while ( (c = fgetc(file)) != EOF ) {
        text.append(static_cast<char>(c));
    }
    fclose(file);
    return text.toString();
}

CommandLineParseResult
parseSample(SampleProgram &program, const char *const *arguments, int count) {
    java::ArrayList<java::String> list;
    for ( int i = 0; i < count; i++ ) {
        list.add(java::String(arguments[i]));
    }
    return program.parser.parse(list);
}

}

TEST(CommandLineHelpFormatterTest, HelpTextMatchesTheGolden) {
    // Arrange
    SampleProgram program(false);
    java::StringBuilder text;

    // Act
    CommandLineHelpFormatter::appendHelp(program.parser, text);

    // Assert
    EXPECT_STREQ(text.toString().c_str(), readGolden("sampleHelp.txt").c_str());
}

TEST(CommandLineHelpFormatterTest, MarkdownReferenceMatchesTheGolden) {
    // Arrange
    SampleProgram program(false);
    java::StringBuilder text;

    // Act
    CommandLineHelpFormatter::appendMarkdown(program.parser, text);

    // Assert
    EXPECT_STREQ(text.toString().c_str(), readGolden("sampleReference.md").c_str());
}

TEST(CommandLineHelpFormatterTest, ConfigurationMatchesTheGolden) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--method", "path-tracing", "--width", "800", "--gamma", "2.2", "-o", "out file.png",
        "--no-backface-culling", "--with", "shadows,lights", "--camera-position", "1", "-2.5", "1e-7",
        "--overlay", "logo.png", "--overlay=frame 2.png", "--path-tracing-russian-roulette", "-display", ":0",
        "my scene.mgf"};
    java::StringBuilder text;

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 22);
    CommandLineHelpFormatter::appendConfiguration(program.parser, result, text);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_STREQ(text.toString().c_str(), readGolden("sampleConfiguration.txt").c_str());
}

TEST(CommandLineHelpFormatterTest, ConfigurationReadsBackToTheSameValues) {
    // Arrange: the printed configuration (with no quoted values), split at the spaces
    SampleProgram program(false);
    const char *arguments[] = {"--method", "path-tracing", "--gamma", "0.30000000000000004", "--seed", "-3",
        "--white-point", "0.1", "0.2", "--title-text", "plain", "scene"};
    java::StringBuilder text;
    const CommandLineParseResult result = parseSample(program, arguments, 12);
    CommandLineHelpFormatter::appendConfiguration(program.parser, result, text);
    java::ArrayList<java::String> words;
    const java::String printed = text.toString();
    int begin = 0;
    for ( int i = 0; i <= printed.length(); i++ ) {
        const char c = i < printed.length() ? printed.charAt(i) : ' ';
        if ( c == ' ' || c == '\n' || c == '\\' ) {
            if ( i > begin ) {
                words.add(printed.substring(begin, i));
            }
            begin = i + 1;
        }
    }
    words.remove(0L);
    SampleProgram again(false);

    // Act
    const CommandLineParseResult againResult = again.parser.parse(words);

    // Assert
    EXPECT_EQ(againResult.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(again.general.gamma.getValue(), 0.30000000000000004);
    EXPECT_EQ(again.general.seed.getValue(), -3L);
    EXPECT_EQ(again.general.whitePoint.getValue().y, 0.2);
    EXPECT_EQ(again.general.method.getValue(), 1);
    EXPECT_EQ(again.pathTracing.samplesPerPixel.getValue(), 16);
}

namespace {

const CommandLineChoice LONG_CHOICES[] = {
    {"short", 0, "A choice with a description that does not fit in the line of the help, so it is wrapped"},
    {"a-longer-name", 1, "Fits"}
};

class LongChoiceOptions : public CommandLineOptionGroup {
  private:
    ChoiceOption mode;

  public:
    LongChoiceOptions():
        CommandLineOptionGroup("long", "Long options"),
        mode("mode", "MODE", "Mode.", LONG_CHOICES, 2, 1)
    {
        addOption(mode);
    }
};

}

TEST(CommandLineHelpFormatterTest, ChoiceDescriptionsAreWrapped) {
    // Arrange
    LongChoiceOptions options;
    CommandLineParser parser("long", "");
    parser.addGroup(options);
    java::StringBuilder text;

    // Act
    CommandLineHelpFormatter::appendHelp(parser, text);

    // Assert
    const char *expected =
        "  --mode MODE\n"
        "      Mode. Default: a-longer-name.\n"
        "        short          A choice with a description that does not fit in the\n"
        "                       line of the help, so it is wrapped\n"
        "        a-longer-name  Fits\n";
    EXPECT_TRUE(text.toString().endsWith(java::String(expected))) << text.toString().c_str();
}

namespace {

const CommandLineChoice VERY_LONG_CHOICES[] = {
    {"a-name-so-long-that-its-description-would-not-fit", 0, "Described under its name, wrapped at the width of the help like any other text"},
    {"short", 1, ""}
};

class VeryLongChoiceOptions : public CommandLineOptionGroup {
  private:
    ChoiceOption mode;

  public:
    VeryLongChoiceOptions():
        CommandLineOptionGroup("long", "Long options"),
        mode("mode", "MODE", "Mode.", VERY_LONG_CHOICES, 2, 1)
    {
        addOption(mode);
    }
};

}

TEST(CommandLineHelpFormatterTest, ChoiceDescriptionsGoUnderVeryLongNames) {
    // Arrange
    VeryLongChoiceOptions options;
    CommandLineParser parser("long", "");
    parser.addGroup(options);
    java::StringBuilder text;

    // Act
    CommandLineHelpFormatter::appendHelp(parser, text);

    // Assert
    const char *expected =
        "  --mode MODE\n"
        "      Mode. Default: short.\n"
        "        a-name-so-long-that-its-description-would-not-fit\n"
        "            Described under its name, wrapped at the width of the help like any\n"
        "            other text\n"
        "        short\n";
    EXPECT_TRUE(text.toString().endsWith(java::String(expected))) << text.toString().c_str();
}

namespace {

const CommandLineChoice REQUIRED_CHOICES[] = {
    {"one", 0, ""},
    {"two", 1, ""}
};

class RequiredHelpOptions : public CommandLineOptionGroup {
  private:
    ChoiceOption method;
    ColorRgbOption background;

  public:
    RequiredHelpOptions():
        CommandLineOptionGroup("required", "Required options"),
        method("method", "METHOD", "Method.", REQUIRED_CHOICES, 2, 0),
        background("background", "R G B", "Background.")
    {
        method.setRequired();
        addOption(method);
        addOption(background);
    }
};

}

TEST(CommandLineHelpFormatterTest, RequiredOptionsAndNoDefault) {
    // Arrange
    RequiredHelpOptions options;
    CommandLineParser parser("required", "");
    parser.addGroup(options);
    java::StringBuilder text;

    // Act
    CommandLineHelpFormatter::appendHelp(parser, text);

    // Assert
    const char *expected =
        "  --method METHOD\n"
        "      Method. Required.\n"
        "        one\n"
        "        two\n"
        "  --background R G B\n"
        "      Background.\n";
    EXPECT_TRUE(text.toString().endsWith(java::String(expected))) << text.toString().c_str();
}
