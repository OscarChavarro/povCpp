#include <gtest/gtest.h>

#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineHelpFormatter.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineSampleOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"

namespace {

/**
Parses the arguments (without the program name) with a new sample program
*/
CommandLineParseResult
parseSample(SampleProgram &program, const char *const *arguments, int count) {
    java::ArrayList<java::String> list;
    for ( int i = 0; i < count; i++ ) {
        list.add(java::String(arguments[i]));
    }
    return program.parser.parse(list);
}

bool
hasMessageContaining(const CommandLineParseResult &result, const char *text) {
    const CommandLineDiagnostics &diagnostics = result.getDiagnostics();
    for ( int i = 0; i < diagnostics.size(); i++ ) {
        if ( diagnostics.getMessage(i).contains(java::String(text)) ) {
            return true;
        }
    }
    return false;
}

}

TEST(CommandLineParserTest, DefaultsWhenNothingIsGiven) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"scene.mgf"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 1);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(result.getOperandCount(), 1);
    EXPECT_STREQ(result.getOperand(0).c_str(), "scene.mgf");
    EXPECT_EQ(program.general.width.getValue(), 640);
    EXPECT_FALSE(program.general.width.isGiven());
    EXPECT_TRUE(program.general.culling.getValue());
    EXPECT_FALSE(program.general.output.hasValue());
    EXPECT_EQ(program.general.method.getValue(), 0);
}

TEST(CommandLineParserTest, ValuesBySeparateArgumentsAndAfterEquals) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--width", "800", "--gamma=2.2", "--camera-position", "1", "-2.5", "3e2",
        "--white-point=0.31,0.33", "-o", "out.png", "--seed", "-7", "scene.mgf"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 13);

    // Assert: a negative number after an option that takes values is a value
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(program.general.width.getValue(), 800);
    EXPECT_TRUE(program.general.width.isGiven());
    EXPECT_EQ(program.general.gamma.getValue(), 2.2);
    EXPECT_EQ(program.general.cameraPosition.getValue().x(), 1.0);
    EXPECT_EQ(program.general.cameraPosition.getValue().y(), -2.5);
    EXPECT_EQ(program.general.cameraPosition.getValue().z(), 300.0);
    EXPECT_EQ(program.general.whitePoint.getValue().x, 0.31);
    EXPECT_EQ(program.general.whitePoint.getValue().y, 0.33);
    EXPECT_STREQ(program.general.output.getValue().c_str(), "out.png");
    EXPECT_EQ(program.general.seed.getValue(), -7L);
    EXPECT_EQ(result.getOperandCount(), 1);
}

TEST(CommandLineParserTest, FlagsAndNegatedFlags) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--verbose", "--no-backface-culling", "scene.mgf"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 3);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_TRUE(program.general.verbose.getValue());
    EXPECT_FALSE(program.general.culling.getValue());
    EXPECT_TRUE(program.general.culling.isGiven());
}

TEST(CommandLineParserTest, LastOccurrenceWins) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--no-backface-culling", "--backface-culling", "--width", "10", "--width", "20",
        "scene.mgf"};

    // Act
    parseSample(program, arguments, 7);

    // Assert
    EXPECT_TRUE(program.general.culling.getValue());
    EXPECT_EQ(program.general.width.getValue(), 20);
}

TEST(CommandLineParserTest, ChoicesAreExactAndListed) {
    // Arrange
    SampleProgram program(false);
    const char *good[] = {"--method", "gauss-seidel", "scene.mgf"};
    SampleProgram other(false);
    const char *abbreviated[] = {"--method", "gauss", "scene.mgf"};

    // Act
    const CommandLineParseResult goodResult = parseSample(program, good, 3);
    const CommandLineParseResult badResult = parseSample(other, abbreviated, 3);

    // Assert
    EXPECT_EQ(goodResult.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(program.general.method.getValue(), 2);
    EXPECT_EQ(badResult.getStatus(), CommandLineParseResult::ERROR_FOUND);
    EXPECT_TRUE(hasMessageContaining(badResult,
        "option '--method': 'gauss' is not one of ray-casting, path-tracing, gauss-seidel"));
}

TEST(CommandLineParserTest, ChoiceListTakesCommaSeparatedNames) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--with", "textures,lights", "scene.mgf"};
    SampleProgram twice(false);
    const char *repeated[] = {"--with=lights,lights", "scene.mgf"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 3);
    const CommandLineParseResult repeatedResult = parseSample(twice, repeated, 2);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    ASSERT_EQ(program.general.with.getValueListSize(), 2);
    EXPECT_EQ(program.general.with.getValueAt(0), 2);
    EXPECT_EQ(program.general.with.getValueAt(1), 0);
    EXPECT_FALSE(program.general.with.containsValue(1));
    EXPECT_TRUE(hasMessageContaining(repeatedResult, "'lights' is given twice"));
}

TEST(CommandLineParserTest, FileListAddsAFileEachTime) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--overlay", "b.png", "--width", "800", "--overlay=a b.png", "--overlay", "b.png",
        "scene.mgf"};
    SampleProgram withoutFiles(false);
    const char *none[] = {"scene.mgf"};
    SampleProgram withoutValue(false);
    const char *missing[] = {"scene.mgf", "--overlay"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 8);
    const CommandLineParseResult noneResult = parseSample(withoutFiles, none, 1);
    const CommandLineParseResult missingResult = parseSample(withoutValue, missing, 2);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_TRUE(program.general.overlays.isGiven());
    ASSERT_EQ(program.general.overlays.getValueListSize(), 3);
    EXPECT_STREQ(program.general.overlays.getValueAt(0).c_str(), "b.png");
    EXPECT_STREQ(program.general.overlays.getValueAt(1).c_str(), "a b.png");
    EXPECT_STREQ(program.general.overlays.getValueAt(2).c_str(), "b.png");
    EXPECT_EQ(noneResult.getStatus(), CommandLineParseResult::OK);
    EXPECT_FALSE(withoutFiles.general.overlays.hasValue());
    EXPECT_EQ(withoutFiles.general.overlays.getValueListSize(), 0);
    EXPECT_TRUE(hasMessageContaining(missingResult, "option '--overlay' needs 1 value (FILE)"));
}

TEST(CommandLineParserTest, BadValuesAreErrors) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--width", "abc", "--gamma", "20", "--background-color", "0.5", "x", "0",
        "--seed", "1.5", "scene.mgf"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 11);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::ERROR_FOUND);
    EXPECT_EQ(result.getDiagnostics().getErrorCount(), 4);
    EXPECT_TRUE(hasMessageContaining(result, "option '--width': 'abc' is not an integer"));
    EXPECT_TRUE(hasMessageContaining(result, "option '--gamma': 20 is outside [0.1, 10.0]"));
    EXPECT_TRUE(hasMessageContaining(result, "option '--background-color': 'x' is not a number"));
    EXPECT_TRUE(hasMessageContaining(result, "option '--seed': '1.5' is not an integer"));
    EXPECT_EQ(program.general.width.getValue(), 640);
}

TEST(CommandLineParserTest, MissingValuesAreErrors) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"scene.mgf", "--camera-position", "1", "2"};
    SampleProgram attached(false);
    const char *attachedArguments[] = {"--camera-position=1,2", "--verbose=yes", "scene.mgf"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 4);
    const CommandLineParseResult attachedResult = parseSample(attached, attachedArguments, 3);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::ERROR_FOUND);
    EXPECT_TRUE(hasMessageContaining(result, "option '--camera-position' needs 3 values (X Y Z)"));
    EXPECT_TRUE(hasMessageContaining(attachedResult,
        "option '--camera-position' needs 3 values separated by commas (X Y Z)"));
    EXPECT_TRUE(hasMessageContaining(attachedResult, "option '--verbose' takes no value"));
}

TEST(CommandLineParserTest, UnknownOptionSuggestsTheNearestName) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--camera-postion", "1", "2", "3", "--colour", "scene.mgf"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 6);

    // Assert: the values of an unknown option become operands, also reported
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::ERROR_FOUND);
    EXPECT_TRUE(hasMessageContaining(result,
        "unknown option '--camera-postion'; did you mean '--camera-position'?"));
    EXPECT_TRUE(hasMessageContaining(result, "unknown option '--colour'"));
    EXPECT_FALSE(hasMessageContaining(result, "unknown option '--colour';"));
}

TEST(CommandLineParserTest, NoAbbreviations) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--wid", "10", "scene.mgf"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 3);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::ERROR_FOUND);
    EXPECT_TRUE(hasMessageContaining(result, "unknown option '--wid'"));
}

TEST(CommandLineParserTest, OperandsCountAndDoubleDash) {
    // Arrange
    SampleProgram missing(false);
    SampleProgram extra(false);
    const char *extraArguments[] = {"a.mgf", "b.mgf"};
    SampleProgram dashed(false);
    const char *dashedArguments[] = {"--", "--width"};
    SampleProgram negative(false);
    const char *negativeArguments[] = {"-5"};

    // Act
    const CommandLineParseResult missingResult = parseSample(missing, nullptr, 0);
    const CommandLineParseResult extraResult = parseSample(extra, extraArguments, 2);
    const CommandLineParseResult dashedResult = parseSample(dashed, dashedArguments, 2);
    const CommandLineParseResult negativeResult = parseSample(negative, negativeArguments, 1);

    // Assert
    EXPECT_TRUE(hasMessageContaining(missingResult, "missing operand (usage: sample [options] SCENE)"));
    EXPECT_TRUE(hasMessageContaining(extraResult, "unexpected operand 'b.mgf'"));
    EXPECT_EQ(dashedResult.getStatus(), CommandLineParseResult::OK);
    EXPECT_STREQ(dashedResult.getOperand(0).c_str(), "--width");
    EXPECT_EQ(negativeResult.getStatus(), CommandLineParseResult::OK);
    EXPECT_STREQ(negativeResult.getOperand(0).c_str(), "-5");
}

TEST(CommandLineParserTest, GroupRequirementGivesAWarning) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--path-tracing-samples-per-pixel", "4", "scene.mgf"};
    SampleProgram selected(false);
    const char *selectedArguments[] = {"--method", "path-tracing", "--path-tracing-samples-per-pixel", "4",
        "scene.mgf"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 3);
    const CommandLineParseResult selectedResult = parseSample(selected, selectedArguments, 5);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(result.getDiagnostics().getWarningCount(), 1);
    EXPECT_TRUE(hasMessageContaining(result,
        "option '--path-tracing-samples-per-pixel' has no effect: it applies only with --method path-tracing"));
    EXPECT_FALSE(program.pathTracing.isApplicable());
    EXPECT_TRUE(selected.pathTracing.isApplicable());
    EXPECT_EQ(selectedResult.getDiagnostics().size(), 0);
}

TEST(CommandLineParserTest, HelpWinsOverErrors) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--width", "abc", "-h"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 3);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::HELP_REQUESTED);
}

TEST(CommandLineParserTest, PrintConfigurationRequest) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"--print-configuration", "scene.mgf"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 2);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::CONFIGURATION_REQUESTED);
}

TEST(CommandLineParserTest, ToolkitNativeOptions) {
    // Arrange
    SampleProgram program(false);
    const char *arguments[] = {"-display", ":1", "-iconic", "scene.mgf"};

    // Act
    const CommandLineParseResult result = parseSample(program, arguments, 4);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_STREQ(program.window.display.getValue().c_str(), ":1");
    EXPECT_TRUE(program.window.iconic.getValue());
    EXPECT_EQ(result.getKeptArgumentCount(), 0);
}

TEST(CommandLineParserTest, KeepPolicyWritesTheToolkitArgumentsBack) {
    // Arrange: an Xt program takes no operands and lets Xt read the window options
    SampleWindowOptions window(true);
    SampleGeneralOptions general;
    CommandLineParser parser("xprogram", "[options]");
    parser.setUnknownOptionPolicy(CommandLineParser::KEEP_UNKNOWN_OPTIONS);
    parser.addGroup(general);
    parser.addGroup(window);
    char arg0[] = "xprogram";
    char arg1[] = "-xrm";
    char arg2[] = "*background: red";
    char arg3[] = "--width";
    char arg4[] = "12";
    char arg5[] = "-display";
    char arg6[] = ":2";
    char arg7[] = "--verbose";
    char *argv[] = {arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, nullptr};
    int argc = 8;

    // Act
    const CommandLineParseResult result = parser.parse(argc, argv);
    result.writeRemainingArguments(&argc, argv);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(general.width.getValue(), 12);
    EXPECT_TRUE(general.verbose.getValue());
    EXPECT_STREQ(window.display.getValue().c_str(), ":2");
    ASSERT_EQ(argc, 5);
    EXPECT_STREQ(argv[0], "xprogram");
    EXPECT_STREQ(argv[1], "-xrm");
    EXPECT_STREQ(argv[2], "*background: red");
    EXPECT_STREQ(argv[3], "-display");
    EXPECT_STREQ(argv[4], ":2");
    EXPECT_EQ(argv[5], nullptr);
}

TEST(CommandLineParserTest, SystemPropertiesWhenEnabled) {
    // Arrange
    SampleGeneralOptions general;
    CommandLineParser parser("properties", "");
    parser.enableSystemProperties();
    parser.addGroup(general);
    java::ArrayList<java::String> arguments;
    arguments.add(java::String("-Dvitral.commandLineTest=on"));
    arguments.add(java::String("-Dvitral.commandLineFlag"));

    // Act
    const CommandLineParseResult result = parser.parse(arguments);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_STREQ(java::System::getProperty("vitral.commandLineTest").c_str(), "on");
    EXPECT_STREQ(java::System::getProperty("vitral.commandLineFlag").c_str(), "true");
}

TEST(CommandLineParserTest, ReportOutcomeExitCodes) {
    // Arrange
    SampleProgram bad(false);
    const char *badArguments[] = {"--wrong", "scene.mgf"};
    SampleProgram good(false);
    const char *goodArguments[] = {"scene.mgf"};
    int badExit = -1;
    int goodExit = -1;

    // Act
    const CommandLineParseResult badResult = parseSample(bad, badArguments, 2);
    const CommandLineParseResult goodResult = parseSample(good, goodArguments, 1);
    const bool badStops = CommandLineParser::reportOutcome(bad.parser, badResult, &badExit);
    const bool goodStops = CommandLineParser::reportOutcome(good.parser, goodResult, &goodExit);

    // Assert
    EXPECT_TRUE(badStops);
    EXPECT_EQ(badExit, 2);
    EXPECT_FALSE(goodStops);
    EXPECT_EQ(goodExit, 0);
}

TEST(CommandLineValueParserTest, WholeTextNumbers) {
    int integer = 0;
    long longValue = 0;
    double real = 0.0;
    EXPECT_TRUE(CommandLineValueParser::parseInteger(java::String("-42"), &integer));
    EXPECT_EQ(integer, -42);
    EXPECT_FALSE(CommandLineValueParser::parseInteger(java::String("42x"), &integer));
    EXPECT_FALSE(CommandLineValueParser::parseInteger(java::String(""), &integer));
    EXPECT_FALSE(CommandLineValueParser::parseInteger(java::String(" 1"), &integer));
    EXPECT_FALSE(CommandLineValueParser::parseInteger(java::String("4294967296"), &integer));
    EXPECT_TRUE(CommandLineValueParser::parseLong(java::String("4294967296"), &longValue));
    EXPECT_TRUE(CommandLineValueParser::parseDouble(java::String("1e-7"), &real));
    EXPECT_EQ(real, 1e-7);
    EXPECT_TRUE(CommandLineValueParser::parseDouble(java::String("8.16"), &real));
    EXPECT_EQ(real, 8.16);
    EXPECT_FALSE(CommandLineValueParser::parseDouble(java::String("nan"), &real));
    EXPECT_FALSE(CommandLineValueParser::parseDouble(java::String("inf"), &real));
    EXPECT_FALSE(CommandLineValueParser::parseDouble(java::String("0x10"), &real));
    EXPECT_FALSE(CommandLineValueParser::parseDouble(java::String("1.5 "), &real));
}

namespace {

/**
Options bounded only below
*/
class MinimumOptions : public CommandLineOptionGroup {
  private:
    IntegerOption count;
    DoubleOption length;

  public:
    MinimumOptions():
        CommandLineOptionGroup("minimum", "Minimum options"),
        count("count", "N", "A count.", 1),
        length("length", "LENGTH", "A length.", 0.0)
    {
        count.setMinimum(1);
        length.setMinimum(0.0);
        addOption(count);
        addOption(length);
    }

    int getCount() const {
        return count.getValue();
    }
};

}

TEST(CommandLineParserTest, MinimumWithoutMaximum) {
    // Arrange
    MinimumOptions options;
    CommandLineParser parser("minimum", "");
    parser.addGroup(options);
    java::ArrayList<java::String> arguments;
    arguments.add(java::String("--count"));
    arguments.add(java::String("2000000000"));
    arguments.add(java::String("--length=-0.5"));

    // Act
    const CommandLineParseResult result = parser.parse(arguments);

    // Assert
    EXPECT_EQ(options.getCount(), 2000000000);
    EXPECT_EQ(result.getDiagnostics().getErrorCount(), 1);
    EXPECT_TRUE(hasMessageContaining(result, "option '--length': -0.5 is less than 0.0"));
}

namespace {

const CommandLineChoice MODES[] = {
    {"first", 0, "First"},
    {"second", 1, "Second"}
};

/**
A required choice and a color without a default value
*/
class RequiredOptions : public CommandLineOptionGroup {
  private:
    ChoiceOption mode;
    ColorRgbOption background;

  public:
    RequiredOptions():
        CommandLineOptionGroup("required", "Required options"),
        mode("mode", "MODE", "Mode.", MODES, 2, 0),
        background("background", "R G B", "Background; none by default.")
    {
        mode.setRequired();
        background.setRange(0.0, 1.0);
        addOption(mode);
        addOption(background);
    }

    bool hasBackground() const {
        return background.hasValue();
    }
};

}

TEST(CommandLineParserTest, RequiredOptionAndOptionalColor) {
    // Arrange
    RequiredOptions missing;
    CommandLineParser missingParser("required", "");
    missingParser.addGroup(missing);
    RequiredOptions given;
    CommandLineParser givenParser("required", "");
    givenParser.addGroup(given);
    java::ArrayList<java::String> none;
    java::ArrayList<java::String> arguments;
    arguments.add(java::String("--mode=second"));
    arguments.add(java::String("--background=0,0.5,1"));

    // Act
    const CommandLineParseResult missingResult = missingParser.parse(none);
    const CommandLineParseResult givenResult = givenParser.parse(arguments);

    // Assert
    EXPECT_EQ(missingResult.getStatus(), CommandLineParseResult::ERROR_FOUND);
    EXPECT_TRUE(hasMessageContaining(missingResult, "missing required option '--mode'"));
    EXPECT_FALSE(missing.hasBackground());
    EXPECT_EQ(givenResult.getStatus(), CommandLineParseResult::OK);
    EXPECT_TRUE(given.hasBackground());
}

TEST(CommandLineParserTest, RequiredOptionWithBadValueIsNotMissing) {
    // Arrange
    RequiredOptions options;
    CommandLineParser parser("required", "");
    parser.addGroup(options);
    java::ArrayList<java::String> arguments;
    arguments.add(java::String("--mode"));
    arguments.add(java::String("third"));

    // Act
    const CommandLineParseResult result = parser.parse(arguments);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::ERROR_FOUND);
    EXPECT_EQ(result.getDiagnostics().getErrorCount(), 1);
    EXPECT_FALSE(hasMessageContaining(result, "missing required option"));
}

/**
The options of a program written before this framework: a single dash, names
that are numbers, optional values and lists of files
*/
class LegacyOptions : public CommandLineOptionGroup {
  public:
    FileOption wad;
    FileListOption files;
    Vector2DdOption warp;
    IntegerOption turbo;
    IntegerOption skill;
    FlagOption quiet;
    FlagOption doubleSize;

    LegacyOptions():
        CommandLineOptionGroup("legacy", "Legacy options"),
        wad("wad", "Main file.", nullptr),
        files("file", "Files to add."),
        warp("warp", "EPISODE MAP", "Where to start.", Vector2Dd(1.0, 1.0)),
        turbo("turbo", "PERCENT", "Speed of the player.", 100),
        skill("skill", "N", "Skill.", 3),
        quiet("quiet", "Write nothing.", false, false),
        doubleSize("2", "Double size.", false, false)
    {
        CommandLineOption *const options[] = {&wad, &files, &warp, &turbo, &skill, &quiet, &doubleSize};
        files.takeFilesUntilNextOption();
        warp.setOptionalValues(1, "1");
        turbo.setOptionalValues(0, "200");
        for ( int i = 0; i < 7; i++ ) {
            options[i]->setToolkitNative(false);
            addOption(*options[i]);
        }
    }
};

/**
One list of files, the last option that the configuration writes
*/
class OpenEndedOptions : public CommandLineOptionGroup {
  public:
    FileListOption files;

    OpenEndedOptions():
        CommandLineOptionGroup("files", "Files"),
        files("file", "Files to add.")
    {
        files.setToolkitNative(false);
        files.takeFilesUntilNextOption();
        addOption(files);
    }
};

CommandLineParseResult
parseLegacy(CommandLineParser &parser, LegacyOptions &options, const char *const *arguments, int count) {
    java::ArrayList<java::String> list;
    for ( int i = 0; i < count; i++ ) {
        list.add(java::String(arguments[i]));
    }
    parser.setOperandCount(0, CommandLineParser::UNLIMITED_OPERANDS);
    parser.addGroup(options);
    return parser.parse(list);
}

TEST(CommandLineParserTest, OptionalValuesEndAtTheNextOption) {
    // Arrange
    LegacyOptions oneValue;
    CommandLineParser oneParser("legacy", "");
    const char *one[] = {"-warp", "5", "-turbo", "-skill", "4"};
    LegacyOptions allValues;
    CommandLineParser allParser("legacy", "");
    const char *all[] = {"-turbo", "-50", "-warp", "2", "-3", "rest"};
    LegacyOptions atTheEnd;
    CommandLineParser endParser("legacy", "");
    const char *end[] = {"-turbo"};
    LegacyOptions missing;
    CommandLineParser missingParser("legacy", "");
    const char *none[] = {"-warp"};

    // Act
    const CommandLineParseResult oneResult = parseLegacy(oneParser, oneValue, one, 5);
    const CommandLineParseResult allResult = parseLegacy(allParser, allValues, all, 6);
    const CommandLineParseResult endResult = parseLegacy(endParser, atTheEnd, end, 1);
    const CommandLineParseResult missingResult = parseLegacy(missingParser, missing, none, 1);

    // Assert
    EXPECT_EQ(oneResult.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(oneValue.warp.getValue().x, 5.0);
    EXPECT_EQ(oneValue.warp.getValue().y, 1.0);
    EXPECT_EQ(oneValue.turbo.getValue(), 200);
    EXPECT_EQ(oneValue.skill.getValue(), 4);
    EXPECT_EQ(allResult.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(allValues.turbo.getValue(), -50);
    EXPECT_EQ(allValues.warp.getValue().y, -3.0);
    EXPECT_EQ(allResult.getOperandCount(), 1);
    EXPECT_EQ(endResult.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(atTheEnd.turbo.getValue(), 200);
    EXPECT_TRUE(hasMessageContaining(missingResult, "option '-warp' needs at least 1 value (EPISODE MAP)"));
}

TEST(CommandLineParserTest, OpenEndedFileListTakesFilesUpToTheNextOption) {
    // Arrange
    LegacyOptions options;
    CommandLineParser parser("legacy", "");
    const char *arguments[] = {"-file", "a.wad", "b.wad", "-2", "c.wad", "-file", "d.wad", "--", "e.wad"};

    // Act
    const CommandLineParseResult result = parseLegacy(parser, options, arguments, 9);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    ASSERT_EQ(options.files.getValueListSize(), 3);
    EXPECT_STREQ(options.files.getValueAt(1).c_str(), "b.wad");
    EXPECT_STREQ(options.files.getValueAt(2).c_str(), "d.wad");
    EXPECT_TRUE(options.doubleSize.getValue());
    EXPECT_EQ(result.getOperandCount(), 2);
}

TEST(CommandLineParserTest, FirstOccurrenceWins) {
    // Arrange
    LegacyOptions options;
    CommandLineParser parser("legacy", "");
    parser.setRepetitionPolicy(CommandLineParser::FIRST_OCCURRENCE_WINS);
    const char *arguments[] = {"-skill", "2", "-file", "a.wad", "b.wad", "-quiet", "-skill", "4", "-quiet", "-file",
        "c.wad", "d.wad"};
    LegacyOptions lastOptions;
    CommandLineParser lastParser("legacy", "");

    // Act
    const CommandLineParseResult result = parseLegacy(parser, options, arguments, 12);
    const CommandLineParseResult lastResult = parseLegacy(lastParser, lastOptions, arguments, 12);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(options.skill.getValue(), 2);
    EXPECT_EQ(options.files.getValueListSize(), 2);
    EXPECT_EQ(result.getOperandCount(), 0);
    EXPECT_EQ(result.getDiagnostics().size(), 2);
    EXPECT_TRUE(hasMessageContaining(result, "option '-skill' is given several times: only the first one counts"));
    EXPECT_EQ(lastOptions.skill.getValue(), 4);
    EXPECT_EQ(lastOptions.files.getValueListSize(), 4);
    EXPECT_EQ(lastResult.getDiagnostics().size(), 0);
}

TEST(CommandLineParserTest, CaseInsensitiveNamesOnlyWhenEnabled) {
    // Arrange
    LegacyOptions options;
    CommandLineParser parser("legacy", "");
    parser.enableCaseInsensitiveNames();
    LegacyOptions exactOptions;
    CommandLineParser exactParser("legacy", "");
    const char *arguments[] = {"-WAD", "Doom.WAD", "-Skill", "5"};

    // Act
    const CommandLineParseResult result = parseLegacy(parser, options, arguments, 4);
    const CommandLineParseResult exactResult = parseLegacy(exactParser, exactOptions, arguments, 4);

    // Assert
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_STREQ(options.wad.getValue().c_str(), "Doom.WAD");
    EXPECT_EQ(options.skill.getValue(), 5);
    EXPECT_EQ(exactResult.getStatus(), CommandLineParseResult::ERROR_FOUND);
}

TEST(CommandLineParserTest, UnknownOptionsCanBeWarnings) {
    // Arrange
    LegacyOptions options;
    CommandLineParser parser("legacy", "");
    parser.setUnknownOptionPolicy(CommandLineParser::WARN_ABOUT_UNKNOWN_OPTIONS);
    const char *arguments[] = {"-quite", "-skill", "1", "-3"};

    // Act
    const CommandLineParseResult result = parseLegacy(parser, options, arguments, 4);

    // Assert: a number that is not the name of an option is an operand
    EXPECT_EQ(result.getStatus(), CommandLineParseResult::OK);
    EXPECT_EQ(result.getDiagnostics().getErrorCount(), 0);
    EXPECT_TRUE(hasMessageContaining(result, "unknown option '-quite'; did you mean '-quiet'?"));
    EXPECT_EQ(options.skill.getValue(), 1);
    EXPECT_EQ(result.getOperandCount(), 1);
}

TEST(CommandLineParserTest, LegacyOptionsInTheHelpAndTheConfiguration) {
    // Arrange
    LegacyOptions options;
    CommandLineParser parser("legacy", "");
    const char *arguments[] = {"operand", "-file", "a b.wad", "c.wad"};
    java::StringBuilder help;
    java::StringBuilder configuration;
    OpenEndedOptions filesOnly;
    CommandLineParser filesParser("files", "");
    filesParser.setOperandCount(0, 1);
    filesParser.addGroup(filesOnly);
    java::ArrayList<java::String> list;
    for ( int i = 0; i < 4; i++ ) {
        list.add(java::String(arguments[i]));
    }

    // Act
    parseLegacy(parser, options, arguments, 4);
    CommandLineHelpFormatter::appendHelp(parser, help);
    const CommandLineParseResult result = filesParser.parse(list);
    CommandLineHelpFormatter::appendConfiguration(filesParser, result, configuration);

    // Assert
    const java::String text = help.toString();
    EXPECT_TRUE(text.contains(java::String("  -file FILE...\n")));
    EXPECT_TRUE(text.contains(java::String("Takes every file up to the next option.\n")));
    EXPECT_TRUE(text.contains(java::String("  -warp EPISODE [MAP]\n")));
    EXPECT_TRUE(text.contains(java::String("  -turbo [PERCENT]\n")));
    EXPECT_STREQ(configuration.toString().c_str(),
        "files \\\n    -file 'a b.wad' c.wad \\\n    -- \\\n    operand\n");
}
