#include "vsdk/toolkit/common/logging/Logger.h"

#include "render/DeviceRaytracer.h"

// Of a build without the Vulkan module (see CMakeLists.txt)
class DeviceRaytracerAbsent : public DeviceRaytracer {
  public:
    bool open(bool) override
    {
        Logger::reportMessage("DeviceRaytracer", Logger::ERROR, "",
            "--vulkan: this program was compiled without Vulkan\n");
        return false;
    }
    bool setScene(const Scene &, const PovRayRendererConfiguration &, TextureUtils &, double) override
    {
        return false;
    }
    bool render(RenderOutput *) override { return false; }
};

DeviceRaytracer *
DeviceRaytracer::create()
{
    return new DeviceRaytracerAbsent();
}
