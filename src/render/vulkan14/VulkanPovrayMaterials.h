#ifndef __VULKAN_POVRAY_MATERIALS__
#define __VULKAN_POVRAY_MATERIALS__

#include <cstdint>

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/render/vulkan14/solidTexture/VulkanSolidTextureTables.h"

class ColorRgba;
class Matrix4x4d;
class PovRayMaterial;
class PovRayRendererConfiguration;
class RGBAColorPalette;
class Scene;
class SolidTextureNormal;
class SolidTexturePigment;
class TextureUtils;

/**
The materials, the lights and the camera of a POV scene in the tables that
`povrayMaterials.glsl` and `povraySurfaces.glsl` document.
*/
class VulkanPovrayMaterials {
  private:
    VulkanSolidTextureTables tables;
    java::HashMap<const PovRayMaterial *, int> places;
    // Of each material, by its identifier
    java::ArrayList<double> indicesOfRefraction;
    uint32_t pigmentTypes;
    uint32_t bumpTypes;
    bool withTextures;

    // -1 for a null one
    int addInverse(const Matrix4x4d *inverse);
    int addOptionalColor(const ColorRgba *color);
    int addPigment(const SolidTexturePigment *pigment);
    int addPigmentRecord(int type, int parameter, int octaves, int numbersPlace);
    int addPattern(int type, const RGBAColorPalette *palette, int octaves, double turbulence);
    int addColorPair(int type, double mortar, const ColorRgba *color1, const ColorRgba *color2);
    int addBump(const SolidTextureNormal *bump);
    int addBumpRecord(int type, int parameter, double amount, double frequency, double phase);
    static bool isOpaque(const SolidTexturePigment *pigment);
    bool isOpaque(const PovRayMaterial &material) const;
    void addLights(const Scene &scene);
    void addCamera(const Scene &scene);

  public:
    VulkanPovrayMaterials();

    // `textures` with its noise initialized
    void begin(const Scene &scene, const PovRayRendererConfiguration &configuration,
        TextureUtils &textures, double maximumLevel);
    int addMaterial(const PovRayMaterial &material);
    // What the body of a surface needs. `textureInverse`, which may be null,
    // is the one of POV from the world to the space of the texture
    int addAppearance(const PovRayMaterial &material, bool isWithoutShadow,
        const Matrix4x4d *textureInverse, const ColorRgba *objectColor);
    // After the last material
    void end(const Scene &scene);

    const VulkanSolidTextureTables &getTables() const { return tables; }
    uint32_t getPigmentTypes() const { return pigmentTypes; }
    uint32_t getBumpTypes() const { return bumpTypes; }
};

#endif
