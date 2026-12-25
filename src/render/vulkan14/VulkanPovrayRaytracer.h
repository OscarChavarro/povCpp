#ifndef __VULKAN_POVRAY_RAYTRACER__
#define __VULKAN_POVRAY_RAYTRACER__

#include <cstdint>

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanReadbackBuffer.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowRecorder.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

#include "render/DeviceRaytracer.h"

/**
`DeviceRaytracer` with the compute shader `povray.comp`, that writes the image
in memory of the device: there is no window nor surface.
*/
class VulkanPovrayRaytracer : public DeviceRaytracer, private VulkanRowRecorder {
  private:
    static const uint32_t PUSH_CONSTANT_SIZE = 6 * sizeof(int32_t);

    VulkanSession session;
    bool doublePrecision;
    int width;
    int height;
    int firstLine;
    int lastLine;
    VulkanSceneBuffers sceneBuffers;
    VulkanTableBuffers textureBuffers;
    VulkanReadbackBuffer outputBuffer;
    VulkanComputePipeline pipeline;
    java::ArrayList<VkDescriptorBufferInfo> boundBuffers;

    // File that keeps the compiled shader of the types of a scene, or empty
    java::String getCachePath(uint32_t geometryTypes, uint32_t pigmentTypes, uint32_t bumpTypes) const;
    bool createPipeline(uint32_t geometryTypes, uint32_t pigmentTypes, uint32_t bumpTypes);
    bool writeLines(RenderOutput *output);
    void cmdComputeRows(VkCommandBuffer cmd, int firstRow, int rowCount) override;
    VkPipelineStageFlags2 getShaderStage() const override;

  public:
    VulkanPovrayRaytracer();
    ~VulkanPovrayRaytracer() override;

    bool open(bool doublePrecision) override;
    bool setScene(const Scene &scene, const PovRayRendererConfiguration &configuration,
        TextureUtils &textures, double maximumLevel) override;
    bool render(RenderOutput *output) override;
};

#endif
