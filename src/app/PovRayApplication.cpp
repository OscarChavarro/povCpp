#include "app/ImageOutputAdapter.h"
#include "app/PovRayApplication.h"
#include "app/options/CommandLineOptions.h"
#include "environment/material/povray/PovRayMaterial.h"
#include "io/image/PngFormat.h"
#include "io/image/RawDumpFormat.h"
#include "io/image/RawFormat.h"
#include "io/image/TargaFormat.h"
#include "io/pov/material/LoadedImageRegistry.h"
#include "io/pov/scene/SceneParser.h"
#include "vsdk/toolkit/common/logging/Logger.h"

void
PovRayApplication::printProgress(const char *message)
{
    Logger::reportMessage("PovRayApplication", Logger::WARNING, "", message);
}

void
PovRayApplication::printStatistics(
    const PovRayRenderStatistics &stats,
    const Scene &frame,
    const PovRayRendererConfiguration &inputConfiguration)
{
    char buffer[1024];
    const long pixelsInImage =
        (long)frame.getScreenWidth() * (long)frame.getScreenHeight();

    snprintf(buffer, sizeof(buffer), "\n%s statistics",
        inputConfiguration.getInputFileName());
    printProgress(buffer);

    if (pixelsInImage > stats.getNumberOfPixels()) {
        printProgress("  Partial Image Rendered");
    }

    printProgress("--------------------------------------");
    snprintf(buffer, sizeof(buffer), "Resolution %d x %d", frame.getScreenWidth(),
        frame.getScreenHeight());
    printProgress(buffer);

    const RenderRayStatistics *rays = stats.getRayStatistics();
    snprintf(buffer, sizeof(buffer),
        "# Rays:  %10lld     # Pixels:  %10ld  # Pixels super-sampled: %10ld",
        rays->getRays(), stats.getNumberOfPixels(),
        stats.getNumberOfPixelsSuperSampled());
    printProgress(buffer);

    printProgress("  Ray->Shape Intersection Tests:");
    printProgress("    type                 Tests     Succeeded    Percentage");
    printProgress("  -----------------------------------------------------------");

    auto logIntersectionRow = [this, &buffer](const char *label, long tests, long succeeded) {
        if (tests) {
            snprintf(buffer, sizeof(buffer), "%s %10ld  %10ld  %10.2f", label, tests, succeeded,
                (((double)succeeded / (double)tests) * 100.0));
            printProgress(buffer);
        }
    };

    const GeometryStatistics *geometryStats = stats.getGeometryStatistics();
    logIntersectionRow("  Sphere                  ", geometryStats->getRaySphereTests(), geometryStats->getRaySphereTestsSucceeded());
    logIntersectionRow("  Plane         ", geometryStats->getRayPlaneTests(), geometryStats->getRayPlaneTestsSucceeded());
    logIntersectionRow("  Triangle     ", geometryStats->getRayTriangleTests(), geometryStats->getRayTriangleTestsSucceeded());
    logIntersectionRow("  Quadric       ", geometryStats->getRayQuadricTests(), geometryStats->getRayQuadricTestsSucceeded());
    logIntersectionRow("  Blob          ", geometryStats->getRayBlobTests(), geometryStats->getRayBlobTestsSucceeded());
    logIntersectionRow("  RayCastingBox           ", geometryStats->getRayBoxTests(), geometryStats->getRayBoxTestsSucceeded());
    logIntersectionRow("  Quartic\\Poly ", geometryStats->getRayPolyTests(), geometryStats->getRayPolyTestsSucceeded());
    logIntersectionRow("  Bezier Patch ", geometryStats->getRayBicubicTests(), geometryStats->getRayBicubicTestsSucceeded());
    logIntersectionRow("  Height field   ", geometryStats->getRayHtFieldTests(), geometryStats->getRayHtFieldTestsSucceeded());
    logIntersectionRow("  Bounds        ", geometryStats->getBoundingRegionTests(), geometryStats->getBoundingRegionTestsSucceeded());
    logIntersectionRow("  Clips         ", geometryStats->getClippingRegionTests(), geometryStats->getClippingRegionTestsSucceeded());

    if (stats.getSolidTextureStatistics()->getCallsToNoise()) {
        snprintf(buffer, sizeof(buffer), "  Calls to Noise:    %10ld", stats.getSolidTextureStatistics()->getCallsToNoise());
        printProgress(buffer);
    }
    if (stats.getSolidTextureStatistics()->getCallsToDNoise()) {
        snprintf(buffer, sizeof(buffer), "  Calls to DNoise:  %10ld", stats.getSolidTextureStatistics()->getCallsToDNoise());
        printProgress(buffer);
    }
    if (rays->getShadowRays()) {
        snprintf(buffer, sizeof(buffer),
            "  Shadow Ray Tests: %10lld      Blocking Objects Found:  %10ld",
            rays->getShadowRays(), 0L);
        printProgress(buffer);
    }
    if (rays->getReflectedRays()) {
        snprintf(buffer, sizeof(buffer), "  Reflected Rays:    %10lld", rays->getReflectedRays());
        printProgress(buffer);
    }
    if (rays->getRefractedRays()) {
        snprintf(buffer, sizeof(buffer), "  Refracted Rays:    %10lld", rays->getRefractedRays());
        printProgress(buffer);
    }
    if (rays->getTransmittedRays()) {
        snprintf(buffer, sizeof(buffer), "  Transmitted Rays: %10lld", rays->getTransmittedRays());
        printProgress(buffer);
    }

    if (stats.getUsedTime() != 0.0) {
        const int hours = (int)stats.getUsedTime() / 3600;
        const int minutes = (int)(stats.getUsedTime() - hours * 3600) / 60;
        const double seconds =
            stats.getUsedTime() - (double)(hours * 3600 + minutes * 60);
        snprintf(buffer, sizeof(buffer),
            "  Time For Trace:    %2d hours %2d minutes %4.2f seconds", hours,
            minutes, seconds);
        printProgress(buffer);
    }
}

void
PovRayApplication::run(int argc, char *argv[])
{
    initializeFromCommandLine(argc, argv);
    if (configuration.hasOptionFlags(PovRayRendererConfiguration::VULKAN)) {
        openDevice();
        configureOutputTarget();
        parseSceneDescription();
        runOnDevice();
        return;
    }
    configureOutputTarget();
    parseSceneDescription();
    prepareRendering();
    runRenderLoop();
    finalizeRun();
}

void
PovRayApplication::initializeFromCommandLine(int argc, char *argv[])
{
    if (argc == 1) {
        CommandLineOptions::usage();
    }

    initVars();
    fileLocator.clearSearchPaths();

    CommandLineOptions::loadDefaults(configuration, fileLocator, scene);
    CommandLineOptions::parseArguments(argc, argv, configuration, fileLocator, scene);

    if (configuration.getLastLine() == -1) {
        configuration.setLastLine(
            engine.getScene().getScreenHeight());
    }
}

void
PovRayApplication::configureOutputTarget()
{
    if (!configuration.hasOptionFlags(PovRayRendererConfiguration::DISK_WRITE)) {
        return;
    }

    switch (configuration.getOutputFormat()) {
    case '\0':
    case 'd':
    case 'D':
        if ((selectedImageOutput = new RawDumpFormat()) == nullptr) {
            closeAll();
            exit(1);
        }
        break;
    case 'r':
    case 'R':
        if ((selectedImageOutput = new RawFormat()) == nullptr) {
            closeAll();
            exit(1);
        }
        break;
    case 't':
    case 'T':
        if ((selectedImageOutput = new TargaFormat()) == nullptr) {
            closeAll();
            exit(1);
        }
        break;
    case 'n':
    case 'N':
        if (!PngFormat::isAvailable()) {
            Logger::reportMessage("PovRayApplication", Logger::FATAL_ERROR, "",
                "This program was compiled without PNG support\n");
        }
        selectedImageOutput = new PngFormat();
        break;
    default:
        {
            char _logMsg[1024];
            snprintf(_logMsg, sizeof(_logMsg), "Unrecognized output file format %c\n", configuration.getOutputFormat());
            Logger::reportMessage("PovRayApplication", Logger::FATAL_ERROR, "", _logMsg);
        }
    }

    selectedImageOutput->setFileLocator(&fileLocator);
    engine.setOutputFileInputStream(
        new ImageOutputAdapter(selectedImageOutput));

    if (!configuration.hasOutputFileName()) {
        configuration.setOutputFileName(
            engine.getOutputFileInputStream()->defaultFileName());
    }
}

void
PovRayApplication::parseSceneDescription()
{
    ParserContext ctx;
    ctx.tokenizer().setCaseSensitiveIdentifiers(configuration.getTokenizerCaseSensitiveMode());
    ctx.tokenizer().setMaxSymbols(configuration.getTokenizerMaxSymbols());
    ctx.tokenizer().setFileLocator(&fileLocator);
    ctx.tokenizer().initializeTokenizer(configuration.getInputFileName());
    printProgress("Parsing...");

    ctx.setDiagnostics(
        configuration.hasOptionFlags(PovRayRendererConfiguration::VERBOSE_FILE),
        configuration.getStatFileName());
    ctx.setCsgRoth(configuration.hasOptionFlags(PovRayRendererConfiguration::CSG_ROTH));
    ctx.setAntialiasThreshold(configuration.getAntialiasThreshold());
    ctx.setRuntimeState(&runtimeState);
    SceneParser::parse(&engine.getScene(), ctx);
    ctx.tokenizer().terminateTokenizer();
}

// Before anything is read or written: without a device there is nothing to do
void
PovRayApplication::openDevice()
{
    if (configuration.hasOptionFlags(PovRayRendererConfiguration::ANTIALIAS) ||
        configuration.hasOptionFlags(PovRayRendererConfiguration::CONTINUE_TRACE)) {
        Logger::reportMessage("PovRayApplication", Logger::FATAL_ERROR, "",
            "--vulkan has no antialiasing (+a) and does not continue an image (+c)\n");
    }
    device = DeviceRaytracer::create();
    if (!device->open(configuration.hasOptionFlags(PovRayRendererConfiguration::VULKAN_DOUBLE))) {
        exit(1);
    }
}

void
PovRayApplication::openOutput()
{
    if (engine.getOutputFileInputStream()->open(
            configuration.getOutputFileNameBuffer(),
            &engine.getScene().getScreenWidth(), &engine.getScene().getScreenHeight(),
            configuration.getFileBufferSize(), RenderOutput::WRITE_MODE,
            configuration.getFirstLine()) != 1) {
        Logger::reportMessage("PovRayApplication", Logger::ERROR, "", "Error opening output file\n");
        closeAll();
        exit(1);
    }
}

void
PovRayApplication::runOnDevice()
{
    textureUtils.initialize(statistics.getSolidTextureStatistics());
    textureUtils.initializeNoise(PovRayMaterial::DEFAULT_NUMBER_OF_WAVES);
    // The output is not touched when the scene cannot be rendered
    if (!device->setScene(scene, configuration, textureUtils, runtimeState.getMaxTraceLevel())) {
        exit(1);
    }
    const bool isWritten = configuration.hasOptionFlags(PovRayRendererConfiguration::DISK_WRITE);
    if (isWritten) {
        openOutput();
    }
    if (!device->render(isWritten ? engine.getOutputFileInputStream() : nullptr)) {
        exit(1);
    }
    closeAll();
    LoadedImageRegistry::freeAll();
    printProgress("Done Tracing");
}

void
PovRayApplication::prepareRendering()
{
    if (configuration.hasOptionFlags(PovRayRendererConfiguration::DISPLAY)) {
        printProgress("Displaying...\n");
    }

    engine.buildBakedScene();

    if (configuration.hasOptionFlags(PovRayRendererConfiguration::DISK_WRITE)) {
        if (configuration.hasOptionFlags(PovRayRendererConfiguration::CONTINUE_TRACE)) {
            if (engine.getOutputFileInputStream()->open(
                    configuration.getOutputFileNameBuffer(),
                    &engine.getScene().getScreenWidth(), &engine.getScene().getScreenHeight(),
                    configuration.getFileBufferSize(), RenderOutput::READ_MODE,
                    configuration.getFirstLine()) != 1) {
                Logger::reportMessage("PovRayApplication", Logger::ERROR, "", "Error opening continue trace output file");
                char buffer[512];
                snprintf(buffer, sizeof(buffer), "Opening new output file %s.", configuration.getOutputFileName());
                printProgress(buffer);
                configuration.clearOptionFlags(PovRayRendererConfiguration::CONTINUE_TRACE);

                if (engine.getOutputFileInputStream()->open(
                        configuration.getOutputFileNameBuffer(),
                        &engine.getScene().getScreenWidth(), &engine.getScene().getScreenHeight(),
                        configuration.getFileBufferSize(), RenderOutput::WRITE_MODE,
                        configuration.getFirstLine()) != 1) {
                    Logger::reportMessage("PovRayApplication", Logger::ERROR, "", "Error opening output file\n");
                    closeAll();
                    exit(1);
                }
            }

            engine.initializeRenderer();
            if (configuration.hasOptionFlags(PovRayRendererConfiguration::CONTINUE_TRACE)) {
                engine.readRenderedPart();
            }
        } else {
            openOutput();
            engine.initializeRenderer();
        }
    } else {
        engine.initializeRenderer();
    }

    engine.getIntersectionQueuePool().init();
    textureUtils.initialize(statistics.getSolidTextureStatistics());
    textureUtils.initializeNoise(PovRayMaterial::DEFAULT_NUMBER_OF_WAVES);
}

void
PovRayApplication::runRenderLoop()
{
    if (configuration.hasOptionFlags(PovRayRendererConfiguration::VERBOSE) && (configuration.getVerboseFormat() != '1')) {
        printProgress("Rendering...");
    } else if (configuration.hasOptionFlags(PovRayRendererConfiguration::VERBOSE) && (configuration.getVerboseFormat() == '1')) {
        char buffer[512];
        snprintf(buffer, sizeof(buffer), "POV-Ray rendering %s to %s :",
            configuration.getInputFileName(), configuration.getOutputFileName());
        printProgress(buffer);
    }

    if (configuration.hasOptionFlags(PovRayRendererConfiguration::PARALLEL)) {
        engine.startTracingParallel();
    } else {
        engine.startTracing();
    }
}

void
PovRayApplication::finalizeRun()
{
    closeAll();
    printStatistics(statistics, engine.getScene(), configuration);

    // image_map/bump_map/material_map images are intentionally shared (not
    // cloned) by every PovRayMaterial generation/clone that references them
    // (see LoadedImageRegistry), so they can only be freed once rendering -
    // the last thing that could still read one via a texture lookup - has
    // fully finished. runRenderLoop() (called before finalizeRun() in run())
    // is synchronous, so this is safe here.
    LoadedImageRegistry::freeAll();

    printProgress("Done Tracing");
}

void
PovRayApplication::initVars()
{
    configuration.reset();
    runtimeState.reset();
    statistics.reset();

    engine.getScene().setScreenHeight(100);
    engine.getScene().setScreenWidth(100);
}

void
PovRayApplication::closeAll()
{
    if (engine.getOutputFileInputStream()) {
        engine.getOutputFileInputStream()->close();
        delete engine.getOutputFileInputStream();
        engine.setOutputFileInputStream(nullptr);
    }
    if (selectedImageOutput) {
        delete selectedImageOutput;
        selectedImageOutput = nullptr;
    }
}
