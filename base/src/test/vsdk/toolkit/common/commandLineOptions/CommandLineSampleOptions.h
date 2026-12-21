#ifndef __COMMAND_LINE_SAMPLE_OPTIONS__
#define __COMMAND_LINE_SAMPLE_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/ChoiceListOption.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/ColorRgbOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileListOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/common/commandLineOptions/LongOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"
#include "vsdk/toolkit/common/commandLineOptions/Vector2DdOption.h"
#include "vsdk/toolkit/common/commandLineOptions/Vector3DdOption.h"

/**
The options of a sample renderer, one of each kind, for the tests of the
command line framework and its golden texts (etc/commandLineOptions)
*/
class SampleGeneralOptions : public CommandLineOptionGroup {
  public:
    static const CommandLineChoice METHODS[];
    static const int METHOD_COUNT = 3;
    static const CommandLineChoice FEATURES[];
    static const int FEATURE_COUNT = 3;

    ChoiceOption method;
    IntegerOption width;
    LongOption seed;
    DoubleOption gamma;
    FileOption output;
    StringOption title;
    FlagOption verbose;
    FlagOption culling;
    ChoiceListOption with;
    FileListOption overlays;
    Vector3DdOption cameraPosition;
    Vector2DdOption whitePoint;
    ColorRgbOption background;

    SampleGeneralOptions():
        CommandLineOptionGroup("general", "General options"),
        method("method", "METHOD", "Rendering method.", METHODS, METHOD_COUNT, 0),
        width("width", "N", "Width of the output image, in pixels.", 640),
        seed("seed", "N", "Seed of the random numbers.", 12345L),
        gamma("gamma", "GAMMA", "Gamma of the display.", 1.7),
        output("output", "Image file to write.", nullptr),
        title("title-text", "TEXT", "Text written in the image corner.", "rendered with VITRAL"),
        verbose("verbose", "Write more messages on standard error.", false, false),
        culling("backface-culling", "Skip the faces that look away from the camera.", true, true),
        with("with", "FEATURE,...", "Features to turn on, separated by commas.", FEATURES, FEATURE_COUNT),
        overlays("overlay", "Image to draw over the result."),
        cameraPosition("camera-position", "X Y Z", "Position of the camera.", Vector3Dd(10.0, 0.0, 0.0)),
        whitePoint("white-point", "X Y", "CIE xy chromaticity of the white.", Vector2Dd(0.3333, 0.3333)),
        background("background-color", "R G B", "Color of the background.", ColorRgb(0.0, 0.0, 0.0))
    {
        width.setRange(1, 65536);
        gamma.setRange(0.1, 10.0);
        background.setRange(0.0, 1.0);
        output.setShortName('o');
        addOption(method);
        addOption(width);
        addOption(seed);
        addOption(gamma);
        addOption(output);
        addOption(title);
        addOption(verbose);
        addOption(culling);
        addOption(with);
        addOption(overlays);
        addOption(cameraPosition);
        addOption(whitePoint);
        addOption(background);
    }
};

/**
Options that apply only with `--method path-tracing`
*/
class SamplePathTracingOptions : public CommandLineOptionGroup {
  public:
    IntegerOption samplesPerPixel;
    FlagOption russianRoulette;

    explicit SamplePathTracingOptions(const ChoiceOption &method):
        CommandLineOptionGroup("path-tracing", "Path tracing options"),
        samplesPerPixel("path-tracing-samples-per-pixel", "N", "Paths traced through each pixel.", 16),
        russianRoulette("path-tracing-russian-roulette", "End paths at random, unbiased.", false, true)
    {
        samplesPerPixel.setRange(1, 1000000);
        addOption(samplesPerPixel);
        addOption(russianRoulette);
        setRequirement(method, 1);
    }
};

/**
Window system options in the X Toolkit spelling
*/
class SampleWindowOptions : public CommandLineOptionGroup {
  public:
    StringOption display;
    FlagOption iconic;

    explicit SampleWindowOptions(bool passToToolkit):
        CommandLineOptionGroup("window", "Window system options"),
        display("display", "NAME", "X display to connect to.", nullptr),
        iconic("iconic", "Start minimized.", false, false)
    {
        display.setToolkitNative(passToToolkit);
        iconic.setToolkitNative(passToToolkit);
        addOption(display);
        addOption(iconic);
    }
};

/**
The sample program: its parser and its groups
*/
class SampleProgram {
  public:
    SampleGeneralOptions general;
    SamplePathTracingOptions pathTracing;
    SampleWindowOptions window;
    CommandLineParser parser;

    explicit SampleProgram(bool passWindowOptionsToToolkit):
        general(),
        pathTracing(general.method),
        window(passWindowOptionsToToolkit),
        parser("sample", "[options] SCENE")
    {
        parser.setDescription("Renders SCENE with the selected method. A sample of every kind of option, "
            "for the tests of the command line framework.");
        parser.setOperandCount(1, 1);
        parser.enablePrintConfiguration();
        parser.addGroup(general);
        parser.addGroup(pathTracing);
        parser.addGroup(window);
    }
};

#endif
