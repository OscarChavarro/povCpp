#include <cstdio>
#include <cstdlib>

#include "java/io/File.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/processing/StopWatch.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowSubmitter.h"

#include "environment/scene/Scene.h"
#include "render/PovRayRendererConfiguration.h"
#include "render/RenderOutput.h"
#include "render/vulkan14/VulkanPovrayGeometry.h"
#include "render/vulkan14/VulkanPovrayMaterials.h"
#include "render/vulkan14/VulkanPovrayRaytracer.h"

static void
report(int level, const char *text)
{
    Logger::reportMessage("VulkanPovrayRaytracer", level, "", text);
}

DeviceRaytracer *
DeviceRaytracer::create()
{
    return new VulkanPovrayRaytracer();
}

VulkanPovrayRaytracer::VulkanPovrayRaytracer() :
    doublePrecision(false), width(0), height(0), firstLine(0), lastLine(0)
{
}

VulkanPovrayRaytracer::~VulkanPovrayRaytracer()
{
    if (session.isInitialized()) {
        pipeline.destroy();
        sceneBuffers.destroy();
        textureBuffers.destroy();
        outputBuffer.destroy();
    }
}

bool
VulkanPovrayRaytracer::open(bool isDoublePrecision)
{
    doublePrecision = isDoublePrecision;
    if (!session.init(false)) {
        report(Logger::ERROR, "--vulkan: there is no usable Vulkan 1.4 device\n");
        return false;
    }
    session.getSpirvReader().addSearchPath(POVRAY_VULKAN_SHADERS);
    sceneBuffers.init(session.getAllocator());
    textureBuffers.init(session.getAllocator());
    outputBuffer.init(session.getAllocator());
    return true;
}

java::String
VulkanPovrayRaytracer::getCachePath(uint32_t geometryTypes, uint32_t pigmentTypes, uint32_t bumpTypes) const
{
    const char *cache = getenv("XDG_CACHE_HOME");
    const char *home = getenv("HOME");
    java::String directory;
    if (cache != nullptr && cache[0] == '/') {
        directory = java::String(cache) + "/povCpp";
    } else if (home != nullptr && home[0] == '/') {
        directory = java::String(home) + "/.cache/povCpp";
    } else {
        return java::String();
    }
    const java::File file(directory);
    if (!file.isDirectory() && !file.mkdirs()) {
        return java::String();
    }
    // With a display the driver of NVIDIA compiles with other settings, and
    // rejects what it compiled without it
    const char *display = getenv("DISPLAY");
    char name[96];
    snprintf(name, sizeof(name), "/vulkan-%x-%x-%x%s%s.bin", geometryTypes, pigmentTypes, bumpTypes,
        doublePrecision ? "-double" : "", display != nullptr && display[0] != '\0' ? "-display" : "");
    return directory + name;
}

bool
VulkanPovrayRaytracer::createPipeline(uint32_t geometryTypes, uint32_t pigmentTypes, uint32_t bumpTypes)
{
    const uint32_t bindingCount = VulkanSceneBuffers::BINDING_COUNT + VulkanTableBuffers::BINDING_COUNT + 1;
    pipeline.reset();
    for (uint32_t i = 0; i < bindingCount; i++) {
        pipeline.getBindings().addBinding(
            i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT);
    }
    pipeline.addSpecializationConstant(0, geometryTypes);
    // The solids of POV are not the ones of `csgBody.glsl`
    pipeline.addSpecializationConstant(1, 0);
    pipeline.addSpecializationConstant(2, pigmentTypes);
    pipeline.addSpecializationConstant(3, bumpTypes);
    // The compiler of the driver may take longer than the image
    const java::String cachePath = getCachePath(geometryTypes, pigmentTypes, bumpTypes);
    if (cachePath.length() > 0) {
        session.loadPipelineCache(cachePath);
    }
    if (!pipeline.create(session.getDevice(), session.getPipelineCache(), session.getSpirvReader(),
            doublePrecision ? "povray.comp.double.spv" : "povray.comp.spv", PUSH_CONSTANT_SIZE)) {
        return false;
    }
    if (cachePath.length() > 0) {
        session.savePipelineCache(cachePath);
    }
    return true;
}

bool
VulkanPovrayRaytracer::setScene(const Scene &scene, const PovRayRendererConfiguration &configuration,
    TextureUtils &textures, double maximumLevel)
{
    width = scene.getScreenWidth();
    height = scene.getScreenHeight();
    firstLine = configuration.getFirstLine() < 0 ? 0 : configuration.getFirstLine();
    lastLine = configuration.getLastLine() > height ? height : configuration.getLastLine();

    StopWatch watch;
    watch.start();
    VulkanPovrayMaterials materials;
    materials.begin(scene, configuration, textures, maximumLevel);
    VulkanPovrayGeometry geometry(materials);
    geometry.build(scene);
    materials.end(scene);
    const java::ArrayList<java::String> &unsupported = geometry.getUnsupportedFeatures();
    for (long int i = 0; i < unsupported.size(); i++) {
        char text[256];
        snprintf(text, sizeof(text), "--vulkan: the scene has %s\n", unsupported.get(i).c_str());
        report(Logger::ERROR, text);
    }
    if (unsupported.size() > 0) {
        return false;
    }
    const double preparationTime = watch.getElapsedRealTime();

    watch.start();
    const VulkanSolidTextureTables &tables = materials.getTables();
    VkCommandBuffer cmd = session.getCommandPool().createCommandBuffer();
    sceneBuffers.upload(cmd, geometry.getTables(), doublePrecision);
    textureBuffers.upload(
        cmd, tables.getNumbers(), tables.getIntegers(), tables.getTexels(), doublePrecision);
    session.submitAndWait(cmd);
    const double uploadTime = watch.getElapsedRealTime();

    watch.start();
    if (!createPipeline(geometry.getTables().getGeometryTypes(), materials.getPigmentTypes(),
            configuration.withBumpMapping() ? materials.getBumpTypes() : 0)) {
        report(Logger::ERROR, "--vulkan: the device does not accept the shader\n");
        return false;
    }
    char text[256];
    snprintf(text, sizeof(text),
        "Vulkan on %s: %ld bodies, scene %.3f s, copy %.3f s, shader compiler %.3f s",
        session.getDeviceName().c_str(), geometry.getTables().getBodies().size(), preparationTime,
        uploadTime, watch.getElapsedRealTime());
    report(Logger::WARNING, text);
    return true;
}

void
VulkanPovrayRaytracer::cmdComputeRows(VkCommandBuffer cmd, int firstRow, int rowCount)
{
    const int32_t constants[6] = {0, firstRow, width, rowCount, width, height};
    pipeline.cmdBind(cmd, boundBuffers);
    pipeline.cmdPushConstants(cmd, constants);
    vkCmdDispatch(cmd, VulkanRowSubmitter::getGroupCount(width), VulkanRowSubmitter::getGroupCount(rowCount), 1);
}

VkPipelineStageFlags2
VulkanPovrayRaytracer::getShaderStage() const
{
    return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
}

bool
VulkanPovrayRaytracer::render(RenderOutput *output)
{
    if (width <= 0 || height <= 0 || firstLine >= lastLine) {
        return true;
    }
    StopWatch watch;
    watch.start();
    outputBuffer.resize(sizeof(uint32_t) * static_cast<VkDeviceSize>(width) * height);
    boundBuffers.clear();
    for (uint32_t i = 0; i < VulkanSceneBuffers::BINDING_COUNT; i++) {
        boundBuffers.add(sceneBuffers.getDescriptor(i));
    }
    for (uint32_t i = 0; i < VulkanTableBuffers::BINDING_COUNT; i++) {
        boundBuffers.add(textureBuffers.getDescriptor(i));
    }
    boundBuffers.add(outputBuffer.getDescriptor());
    VulkanRowSubmitter::computeRows(session, *this, firstLine, lastLine);
    char text[128];
    snprintf(text, sizeof(text), "Vulkan: %d lines traced in %.3f s", lastLine - firstLine,
        watch.getElapsedRealTime());
    report(Logger::WARNING, text);
    return writeLines(output);
}

bool
VulkanPovrayRaytracer::writeLines(RenderOutput *output)
{
    const uint32_t *pixels = static_cast<const uint32_t *>(outputBuffer.map());
    if (pixels == nullptr) {
        report(Logger::ERROR, "--vulkan: the image cannot be read from the device\n");
        return false;
    }
    long int incomplete = 0;
    ColorRgba *line = new ColorRgba[width];
    for (int y = firstLine; y < lastLine; y++) {
        for (int x = 0; x < width; x++) {
            const uint32_t value = pixels[static_cast<long int>(y) * width + x];
            // In the middle of each step: the formats of POV round down
            line[x] = ColorRgba(((value & 255u) + 0.5) / 255.5, (((value >> 8) & 255u) + 0.5) / 255.5,
                (((value >> 16) & 255u) + 0.5) / 255.5, 0.0);
            incomplete += (value >> 24) == 0 ? 1 : 0;
        }
        if (output != nullptr) {
            output->writeLine(line, y);
        }
    }
    delete[] line;
    outputBuffer.unmap();
    if (incomplete > 0) {
        char text[128];
        snprintf(text, sizeof(text), "Vulkan: %ld pixels needed more reflections than the device keeps\n",
            incomplete);
        report(Logger::ERROR, text);
    }
    return true;
}
