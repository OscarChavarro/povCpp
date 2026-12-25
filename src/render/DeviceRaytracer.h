#ifndef __DEVICE_RAYTRACER__
#define __DEVICE_RAYTRACER__

class PovRayRendererConfiguration;
class RenderOutput;
class Scene;
class TextureUtils;

/**
A renderer of POV scenes outside of the CPU (`--vulkan`). It takes the scene
as the parser leaves it: `BakedScene` is only of `RenderEngine`. Nothing falls
back to the CPU: each step tells why it cannot go on.
*/
class DeviceRaytracer {
  public:
    virtual ~DeviceRaytracer() {}

    // The one of this build of the program; owned by the caller.
    static DeviceRaytracer *create();

    // False, with a message, when the program or the machine have no device.
    virtual bool open(bool doublePrecision) = 0;
    // False, with a message, when the scene has something without a shader.
    // `textures` with its noise initialized; `maximumLevel` is `max_trace_level`.
    virtual bool setScene(const Scene &scene, const PovRayRendererConfiguration &configuration,
        TextureUtils &textures, double maximumLevel) = 0;
    // Computes the lines of the configuration; `output` may be null.
    virtual bool render(RenderOutput *output) = 0;
};

#endif
