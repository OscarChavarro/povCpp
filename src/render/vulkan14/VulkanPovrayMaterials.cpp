#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/light/SpotLight.h"
#include "vsdk/toolkit/media/palette/RGBAColorPalette.h"

#include "environment/material/normal/BumpMapNormal.h"
#include "environment/material/normal/BumpsNormal.h"
#include "environment/material/normal/DentsNormal.h"
#include "environment/material/normal/RipplesNormal.h"
#include "environment/material/normal/WavesNormal.h"
#include "environment/material/normal/WrinklesNormal.h"
#include "environment/material/pigment/AgatePigment.h"
#include "environment/material/pigment/BozoPigment.h"
#include "environment/material/pigment/BrickPigment.h"
#include "environment/material/pigment/CheckerColorPigment.h"
#include "environment/material/pigment/CheckerTexturePigment.h"
#include "environment/material/pigment/ColourPigment.h"
#include "environment/material/pigment/GradientPigment.h"
#include "environment/material/pigment/GranitePigment.h"
#include "environment/material/pigment/ImageMapPigment.h"
#include "environment/material/pigment/LeopardPigment.h"
#include "environment/material/pigment/MarblePigment.h"
#include "environment/material/pigment/OnionPigment.h"
#include "environment/material/pigment/SpottedPigment.h"
#include "environment/material/pigment/WoodPigment.h"
#include "environment/material/povray/PovRayMaterial.h"
#include "environment/scene/Scene.h"
#include "render/PovRayRendererConfiguration.h"
#include "render/vulkan14/VulkanPovrayMaterials.h"

// Places of the header, of `povraySurfaces.glsl`
static const int SCENE_LIGHT_COUNT = 6;
static const int SCENE_LIGHTS = 7;
static const int SCENE_OPTIONS = 8;
static const int SCENE_MAXIMUM_LEVEL = 9;
static const int SCENE_CAMERA = 10;
static const int SCENE_ATMOSPHERE = 11;
static const int SCENE_HEADER_SIZE = 6;

// Of `povrayMaterials.glsl`
static const int LAYER_SIZE = 6;

enum PigmentType {
    PIGMENT_COLOR,
    PIGMENT_BRICK,
    PIGMENT_CHECKER,
    PIGMENT_CHECKER_TEXTURE,
    PIGMENT_AGATE,
    PIGMENT_BOZO,
    PIGMENT_GRADIENT,
    PIGMENT_GRANITE,
    PIGMENT_IMAGE,
    PIGMENT_LEOPARD,
    PIGMENT_MARBLE,
    PIGMENT_ONION,
    PIGMENT_SPOTTED,
    PIGMENT_WOOD
};

enum BumpType { BUMP_BUMPS, BUMP_DENTS, BUMP_IMAGE, BUMP_RIPPLES, BUMP_WAVES, BUMP_WRINKLES };

VulkanPovrayMaterials::VulkanPovrayMaterials() :
    pigmentTypes(0), bumpTypes(0), withTextures(true)
{
}

void
VulkanPovrayMaterials::begin(const Scene &scene, const PovRayRendererConfiguration &configuration,
    TextureUtils &textures, double maximumLevel)
{
    tables.clear();
    places.clear();
    indicesOfRefraction.clear();
    pigmentTypes = 0;
    bumpTypes = 0;
    withTextures = configuration.withTextures();
    for (int i = 0; i < SCENE_HEADER_SIZE; i++) {
        tables.addInteger(0);
    }
    tables.setNoise(textures, PovRayMaterial::DEFAULT_NUMBER_OF_WAVES);
    tables.setInteger(SCENE_OPTIONS,
        (configuration.withSurfaceLighting() ? 1 : 0) | (configuration.withShadows() ? 2 : 0) |
        (configuration.withTextures() ? 4 : 0) | (configuration.withFilteredShadows() ? 8 : 0) |
        (configuration.withRefraction() ? 16 : 0) | (configuration.withBumpMapping() ? 32 : 0) |
        (configuration.withReflection() ? 64 : 0));
    tables.setInteger(SCENE_MAXIMUM_LEVEL, static_cast<int>(maximumLevel));
    addLights(scene);
    addCamera(scene);
}

void
VulkanPovrayMaterials::addLights(const Scene &scene)
{
    const java::ArrayList<Light *> &lights = scene.getLightSources();
    tables.setInteger(SCENE_LIGHT_COUNT, static_cast<int>(lights.size()));
    tables.setInteger(SCENE_LIGHTS, static_cast<int>(tables.getNumbers().size()));
    for (long int i = 0; i < lights.size(); i++) {
        const Light &light = *lights.get(i);
        tables.addVector(light.getPosition());
        tables.addNumber(light.getEmission().r());
        tables.addNumber(light.getEmission().g());
        tables.addNumber(light.getEmission().b());
        const SpotLight *spot = dynamic_cast<const SpotLight *>(&light);
        tables.addVector(spot == nullptr ? Vector3Dd(0.0, 0.0, 0.0) :
            spot->getPointsAt().subtract(spot->getPosition()).normalized());
        tables.addNumber(spot == nullptr ? 0.0 : spot->getCoefficient());
        tables.addNumber(spot == nullptr ? 0.0 : spot->getRadius());
        tables.addNumber(spot == nullptr ? 0.0 : spot->getFalloff());
        tables.addNumber(spot == nullptr ? 0.0 : 1.0);
    }
}

void
VulkanPovrayMaterials::addCamera(const Scene &scene)
{
    const CameraSnapshot &camera = scene.getViewPoint();
    tables.setInteger(SCENE_CAMERA, tables.addVector(camera.getEyePosition()));
    tables.addVector(camera.getDir());
    tables.addVector(camera.getRightWithScale());
    tables.addVector(camera.getUpWithScale());
}

void
VulkanPovrayMaterials::end(const Scene &scene)
{
    const ColorRgba &fog = scene.getFogColor();
    tables.addNumber(fog.getR());
    tables.addNumber(fog.getG());
    tables.addNumber(fog.getB());
    tables.addNumber(scene.getFogDistance());
    tables.setInteger(SCENE_ATMOSPHERE, tables.addNumber(scene.getAtmosphereIor()));
    for (long int i = 0; i < indicesOfRefraction.size(); i++) {
        tables.addNumber(indicesOfRefraction.get(i));
    }
}

int
VulkanPovrayMaterials::addInverse(const Matrix4x4d *inverse)
{
    return inverse == nullptr ? -1 : tables.addTransformation(inverse->transpose());
}

int
VulkanPovrayMaterials::addOptionalColor(const ColorRgba *color)
{
    return color == nullptr ? -1 : tables.addColor(*color);
}

int
VulkanPovrayMaterials::addPigmentRecord(int type, int parameter, int octaves, int numbersPlace)
{
    pigmentTypes |= 1u << type;
    const int place = tables.addInteger(type);
    tables.addInteger(parameter);
    tables.addInteger(octaves);
    tables.addInteger(numbersPlace);
    return place;
}

int
VulkanPovrayMaterials::addPattern(int type, const RGBAColorPalette *palette, int octaves, double turbulence)
{
    const int palettePlace = tables.addPalette(palette);
    return addPigmentRecord(type, palettePlace, octaves, tables.addNumber(turbulence));
}

int
VulkanPovrayMaterials::addColorPair(int type, double mortar, const ColorRgba *color1, const ColorRgba *color2)
{
    const int numbersPlace = tables.addNumber(mortar);
    tables.addColor(*color1);
    tables.addColor(*color2);
    return addPigmentRecord(type, -1, 0, numbersPlace);
}

int
VulkanPovrayMaterials::addPigment(const SolidTexturePigment *pigment)
{
    if (const ColourPigment *color = dynamic_cast<const ColourPigment *>(pigment)) {
        return addPigmentRecord(PIGMENT_COLOR, -1, 0, tables.addColor(*color->getColor1()));
    }
    if (const BrickPigment *brick = dynamic_cast<const BrickPigment *>(pigment)) {
        return addColorPair(PIGMENT_BRICK, brick->getMortar(), brick->getColor1(), brick->getColor2());
    }
    if (const CheckerColorPigment *checker = dynamic_cast<const CheckerColorPigment *>(pigment)) {
        return addColorPair(PIGMENT_CHECKER, 0.0, checker->getColor1(), checker->getColor2());
    }
    if (const CheckerTexturePigment *checker = dynamic_cast<const CheckerTexturePigment *>(pigment)) {
        int parts[4];
        const ICheckerTextureSlot *slots[2] = {checker->getTexture1(), checker->getTexture2()};
        for (int i = 0; i < 2; i++) {
            parts[2 * i] = addPigment(slots[i]->getPigment());
            parts[2 * i + 1] = addInverse(slots[i]->getTextureTransformationInverse());
        }
        const int place = addPigmentRecord(PIGMENT_CHECKER_TEXTURE, -1, 0, -1);
        for (int i = 0; i < 4; i++) {
            tables.addInteger(parts[i]);
        }
        return place;
    }
    if (const AgatePigment *agate = dynamic_cast<const AgatePigment *>(pigment)) {
        return addPattern(PIGMENT_AGATE, agate->getColorMap(), agate->getOctaves(), 0.0);
    }
    if (const BozoPigment *bozo = dynamic_cast<const BozoPigment *>(pigment)) {
        return addPattern(PIGMENT_BOZO, bozo->getColorMap(), bozo->getOctaves(), bozo->getTurbulence());
    }
    if (const GradientPigment *gradient = dynamic_cast<const GradientPigment *>(pigment)) {
        const int palette = tables.addPalette(gradient->getColorMap());
        const int numbersPlace = tables.addNumber(gradient->getTurbulence());
        tables.addVector(gradient->getTextureGradient());
        return addPigmentRecord(PIGMENT_GRADIENT, palette, gradient->getOctaves(), numbersPlace);
    }
    if (const GranitePigment *granite = dynamic_cast<const GranitePigment *>(pigment)) {
        return addPattern(PIGMENT_GRANITE, granite->getColorMap(), 0, 0.0);
    }
    if (const ImageMapPigment *image = dynamic_cast<const ImageMapPigment *>(pigment)) {
        return image->getImage() == nullptr ? -1 :
            addPigmentRecord(PIGMENT_IMAGE, tables.addImage(*image->getImage()), 0, -1);
    }
    if (const LeopardPigment *leopard = dynamic_cast<const LeopardPigment *>(pigment)) {
        return addPattern(
            PIGMENT_LEOPARD, leopard->getColorMap(), leopard->getOctaves(), leopard->getTurbulence());
    }
    if (const MarblePigment *marble = dynamic_cast<const MarblePigment *>(pigment)) {
        return addPattern(PIGMENT_MARBLE, marble->getColorMap(), marble->getOctaves(), marble->getTurbulence());
    }
    if (const OnionPigment *onion = dynamic_cast<const OnionPigment *>(pigment)) {
        return addPattern(PIGMENT_ONION, onion->getColorMap(), onion->getOctaves(), onion->getTurbulence());
    }
    if (const SpottedPigment *spotted = dynamic_cast<const SpottedPigment *>(pigment)) {
        return addPattern(PIGMENT_SPOTTED, spotted->getColorMap(), 0, 0.0);
    }
    if (const WoodPigment *wood = dynamic_cast<const WoodPigment *>(pigment)) {
        return addPattern(PIGMENT_WOOD, wood->getColorMap(), wood->getOctaves(), wood->getTurbulence());
    }
    // The other ones (`MaterialMapPigment`) add no color
    return -1;
}

int
VulkanPovrayMaterials::addBumpRecord(int type, int parameter, double amount, double frequency, double phase)
{
    bumpTypes |= 1u << type;
    const int place = tables.addInteger(type);
    tables.addInteger(parameter);
    tables.addInteger(tables.addVector(Vector3Dd(amount, frequency, phase)));
    return place;
}

int
VulkanPovrayMaterials::addBump(const SolidTextureNormal *bump)
{
    if (const BumpsNormal *bumps = dynamic_cast<const BumpsNormal *>(bump)) {
        return addBumpRecord(BUMP_BUMPS, 0, bumps->getBumpAmount(), 0.0, 0.0);
    }
    if (const DentsNormal *dents = dynamic_cast<const DentsNormal *>(bump)) {
        return addBumpRecord(BUMP_DENTS, 0, dents->getBumpAmount(), 0.0, 0.0);
    }
    if (const BumpMapNormal *map = dynamic_cast<const BumpMapNormal *>(bump)) {
        return map->getBumpImage() == nullptr ? -1 :
            addBumpRecord(BUMP_IMAGE, tables.addImage(*map->getBumpImage()), map->getBumpAmount(), 0.0, 0.0);
    }
    if (const RipplesNormal *ripples = dynamic_cast<const RipplesNormal *>(bump)) {
        return addBumpRecord(BUMP_RIPPLES, ripples->getNumberOfWaves(), ripples->getBumpAmount(),
            ripples->getFrequency(), ripples->getPhase());
    }
    if (const WavesNormal *waves = dynamic_cast<const WavesNormal *>(bump)) {
        return addBumpRecord(
            BUMP_WAVES, waves->getNumberOfWaves(), waves->getBumpAmount(), waves->getFrequency(), waves->getPhase());
    }
    if (const WrinklesNormal *wrinkles = dynamic_cast<const WrinklesNormal *>(bump)) {
        return addBumpRecord(BUMP_WRINKLES, 0, wrinkles->getBumpAmount(), 0.0, 0.0);
    }
    return -1;
}

static bool
isOpaquePalette(const RGBAColorPalette *palette)
{
    if (palette == nullptr) {
        return true;
    }
    for (int i = 0; i < palette->size(); i++) {
        ColorRgba *color = palette->getColorAt(i);
        const bool isColorOpaque = color->getA() == 0.0;
        delete color;
        if (!isColorOpaque) {
            return false;
        }
    }
    return true;
}

// Whether the alpha of a pigment is 0 everywhere: it lets no light pass
bool
VulkanPovrayMaterials::isOpaque(const SolidTexturePigment *pigment)
{
    if (pigment == nullptr) {
        return true;
    }
    if (const ColourPigment *color = dynamic_cast<const ColourPigment *>(pigment)) {
        return color->getColor1()->getA() == 0.0;
    }
    if (const BrickPigment *brick = dynamic_cast<const BrickPigment *>(pigment)) {
        return brick->getColor1()->getA() == 0.0 && brick->getColor2()->getA() == 0.0;
    }
    if (const CheckerColorPigment *checker = dynamic_cast<const CheckerColorPigment *>(pigment)) {
        return checker->getColor1()->getA() == 0.0 && checker->getColor2()->getA() == 0.0;
    }
    if (const CheckerTexturePigment *checker = dynamic_cast<const CheckerTexturePigment *>(pigment)) {
        return isOpaque(checker->getTexture1()->getPigment()) && isOpaque(checker->getTexture2()->getPigment());
    }
    if (const BozoPigment *bozo = dynamic_cast<const BozoPigment *>(pigment)) {
        return isOpaquePalette(bozo->getColorMap());
    }
    if (const GradientPigment *gradient = dynamic_cast<const GradientPigment *>(pigment)) {
        return isOpaquePalette(gradient->getColorMap());
    }
    if (const GranitePigment *granite = dynamic_cast<const GranitePigment *>(pigment)) {
        return isOpaquePalette(granite->getColorMap());
    }
    if (const MarblePigment *marble = dynamic_cast<const MarblePigment *>(pigment)) {
        return isOpaquePalette(marble->getColorMap());
    }
    if (const WoodPigment *wood = dynamic_cast<const WoodPigment *>(pigment)) {
        return isOpaquePalette(wood->getColorMap());
    }
    // Not known: the shader computes it
    return false;
}

bool
VulkanPovrayMaterials::isOpaque(const PovRayMaterial &material) const
{
    if (!withTextures) {
        return false;
    }
    const java::ArrayList<PovRayMaterial *> &variants = material.getMaterialMapVariants();
    if (variants.size() > 0) {
        for (long int i = 0; i < variants.size(); i++) {
            const PovRayMaterial &variant = *variants.get(i);
            if (&variant == &material || variant.getMaterialMapVariants().size() > 0 || !isOpaque(variant)) {
                return false;
            }
        }
        return true;
    }
    // The alphas of the layers are multiplied
    if (isOpaque(material.getPigment())) {
        return true;
    }
    for (long int i = 0; i < material.getLayers().size(); i++) {
        if (isOpaque(material.getLayers().get(i)->getPigment())) {
            return true;
        }
    }
    return false;
}

int
VulkanPovrayMaterials::addMaterial(const PovRayMaterial &material)
{
    const int *known = places.get(&material);
    if (known != nullptr) {
        return *known;
    }

    const long int layerCount = 1 + material.getLayers().size();
    java::ArrayList<int> layers;
    for (long int i = 0; i < layerCount; i++) {
        const PovRayMaterial &layer = i == 0 ? material : *material.getLayers().get(i - 1);
        layers.add(addPigment(layer.getPigment()));
        layers.add(addBump(layer.getNormal()));
        layers.add(addInverse(layer.getTextureTransformationInverse()));
        layers.add(addOptionalColor(layer.getQuickColor()));
        layers.add(layer.isMetallic() ? 1 : 0);
        layers.add(tables.addNumber(layer.getObjectAmbient()));
        tables.addNumber(layer.getObjectDiffuse());
        tables.addNumber(layer.getObjectBrilliance());
        tables.addNumber(layer.getObjectPhong());
        tables.addNumber(layer.getObjectPhongSize());
        tables.addNumber(layer.getObjectSpecular());
        tables.addNumber(layer.getObjectRoughness());
        tables.addNumber(layer.getObjectReflection());
        tables.addNumber(layer.getTextureRandomness());
    }
    int layersPlace = -1;
    for (long int i = 0; i < layers.size(); i++) {
        const int place = tables.addInteger(layers.get(i));
        layersPlace = i == 0 ? place : layersPlace;
    }
    const int numbersPlace = tables.addNumber(material.getObjectIndexOfRefraction());
    tables.addNumber(material.getObjectRefraction());
    tables.addNumber(material.getObjectTransmit());
    const int id = static_cast<int>(indicesOfRefraction.size());
    indicesOfRefraction.add(material.getObjectIndexOfRefraction());

    // The variants of a variant are not used
    const java::ArrayList<PovRayMaterial *> &variants = material.getMaterialMapVariants();
    const ControlledRGBAImageHDRUncompressed *image = material.getMaterialMapImage();
    const int variantCount = image != nullptr ? static_cast<int>(variants.size()) : 0;
    const int place = tables.addInteger(static_cast<int>(layers.size()) / LAYER_SIZE);
    places.put(&material, place);
    tables.addInteger(layersPlace);
    tables.addInteger(-1);
    tables.addInteger(variantCount);
    tables.addInteger(-1);
    tables.addInteger(isOpaque(material) ? 1 : 0);
    tables.addInteger(numbersPlace);
    tables.addInteger(id);
    if (variantCount > 0) {
        tables.setInteger(place + 2, tables.addImage(*image));
        java::ArrayList<int> variantPlaces;
        for (int i = 0; i < variantCount; i++) {
            variantPlaces.add(addMaterial(*variants.get(i)));
        }
        for (int i = 0; i < variantCount; i++) {
            const int listPlace = tables.addInteger(variantPlaces.get(i));
            if (i == 0) {
                tables.setInteger(place + 4, listPlace);
            }
        }
    }
    return place;
}

int
VulkanPovrayMaterials::addAppearance(const PovRayMaterial &material, bool isWithoutShadow,
    const Matrix4x4d *textureInverse, const ColorRgba *objectColor)
{
    const int materialPlace = addMaterial(material);
    const int transformation = addInverse(textureInverse);
    const int color = addOptionalColor(objectColor);
    const int place = tables.addInteger(materialPlace);
    tables.addInteger(isWithoutShadow ? 1 : 0);
    tables.addInteger(transformation);
    tables.addInteger(color);
    return place;
}
