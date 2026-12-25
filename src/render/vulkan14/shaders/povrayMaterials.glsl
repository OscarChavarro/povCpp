#ifndef POVRAY_MATERIALS_GLSL
#define POVRAY_MATERIALS_GLSL

#include "solidTexture/bumpTextures.glsl"
#include "solidTexture/colorTextures.glsl"
#include "solidTexture/imageTexture.glsl"

// Materials of POV-Ray, written by `VulkanPovrayMaterials` in the tables of
// the solid textures. All the places are of textureIntegers[], except the
// ones of numbers, in textureNumbers[]. A transformation is the place of 12
// numbers, the rows of the map from the world to the texture, or -1.
//
// Material: number of layers, place of the layers, image that chooses one of
//     its variants or -1, number of variants, place of their list, 1 when it
//     lets no light pass, place of index of refraction, refraction, transmit;
//     its identifier
// Layer: pigment or -1, bump or -1, transformation, quick color (4 numbers)
//     or -1, 1 when metallic, place of its numbers: ambient, diffuse,
//     brilliance, phong, phong size, specular, roughness, reflection,
//     randomness
// Pigment: type, palette or image, octaves, place of its numbers (turbulence,
//     gradient; or mortar, two colors), and for a checker of textures, for
//     each of both: pigment, transformation
// Bump: type, waves or image, place of its amount, frequency and phase

const int MATERIAL_LAYER_COUNT = 0;
const int MATERIAL_LAYERS = 1;
const int MATERIAL_IMAGE = 2;
const int MATERIAL_VARIANT_COUNT = 3;
const int MATERIAL_VARIANTS = 4;
const int MATERIAL_IS_OPAQUE = 5;
const int MATERIAL_NUMBERS = 6;
const int MATERIAL_ID = 7;

const int LAYER_PIGMENT = 0;
const int LAYER_BUMP = 1;
const int LAYER_TRANSFORMATION = 2;
const int LAYER_QUICK_COLOR = 3;
const int LAYER_IS_METALLIC = 4;
const int LAYER_NUMBERS = 5;
const int LAYER_SIZE = 6;

const int PIGMENT_COLOR = 0;
const int PIGMENT_BRICK = 1;
const int PIGMENT_CHECKER = 2;
const int PIGMENT_CHECKER_TEXTURE = 3;
const int PIGMENT_AGATE = 4;
const int PIGMENT_BOZO = 5;
const int PIGMENT_GRADIENT = 6;
const int PIGMENT_GRANITE = 7;
const int PIGMENT_IMAGE = 8;
const int PIGMENT_LEOPARD = 9;
const int PIGMENT_MARBLE = 10;
const int PIGMENT_ONION = 11;
const int PIGMENT_SPOTTED = 12;
const int PIGMENT_WOOD = 13;

const int BUMP_BUMPS = 0;
const int BUMP_DENTS = 1;
const int BUMP_IMAGE = 2;
const int BUMP_RIPPLES = 3;
const int BUMP_WAVES = 4;
const int BUMP_WRINKLES = 5;

// Bits of the pigments and of the bumps of the scene: a pipeline is built
// without the code of the other ones
layout(constant_id = 2) const uint PIGMENT_TYPES = 0xFFFFFFFFu;
layout(constant_id = 3) const uint BUMP_TYPES = 0xFFFFFFFFu;

const real TEXTURE_TOLERANCE = real(0.001LF);

rvec3 toTexturePoint(int transformation, rvec3 p)
{
    if ( transformation < 0 ) return p;
    rvec4 h = rvec4(p, real(1.0));
    return rvec3(dot(readTextureNumbers4(transformation), h), dot(readTextureNumbers4(transformation + 4), h),
        dot(readTextureNumbers4(transformation + 8), h));
}

rvec4 evaluatePigment(int pigment, rvec3 p)
{
    // Its textures may also be checkers
    while ( pigment >= 0 && textureIntegers[pigment] == PIGMENT_CHECKER_TEXTURE ) {
        int chosen = pigment + (isOddCheckerCell(p, TEXTURE_TOLERANCE) ? 4 : 6);
        p = toTexturePoint(textureIntegers[chosen + 1], p + TEXTURE_TOLERANCE);
        pigment = textureIntegers[chosen];
    }
    if ( pigment < 0 ) return rvec4(0);
    int type = textureIntegers[pigment];
    int palette = textureIntegers[pigment + 1];
    int octaves = textureIntegers[pigment + 2];
    int n = textureIntegers[pigment + 3];
#define HAS_PIGMENT(TYPE) ((PIGMENT_TYPES & (1u << TYPE)) != 0u)
    switch ( type ) {
      case PIGMENT_COLOR:
        return readTextureNumbers4(n);
      case PIGMENT_BRICK:
        if ( !HAS_PIGMENT(PIGMENT_BRICK) ) break;
        return brickTexture(p, readTextureNumbers4(n + 1), readTextureNumbers4(n + 5), textureNumbers[n]);
      case PIGMENT_CHECKER:
        return readTextureNumbers4(isOddCheckerCell(p, TEXTURE_TOLERANCE) ? n + 1 : n + 5);
      case PIGMENT_AGATE:
        if ( !HAS_PIGMENT(PIGMENT_AGATE) ) break;
        return agateTexture(p, octaves, palette);
      case PIGMENT_BOZO:
        if ( !HAS_PIGMENT(PIGMENT_BOZO) ) break;
        return bozoTexture(p, textureNumbers[n], octaves, palette);
      case PIGMENT_GRADIENT:
        if ( !HAS_PIGMENT(PIGMENT_GRADIENT) ) break;
        return gradientTexture(p, textureNumbers[n], octaves, palette, readTextureNumbers3(n + 1));
      case PIGMENT_GRANITE:
        if ( !HAS_PIGMENT(PIGMENT_GRANITE) ) break;
        return graniteTexture(p, palette);
      case PIGMENT_IMAGE:
        if ( !HAS_PIGMENT(PIGMENT_IMAGE) ) break;
        return imageMapTexture(palette, p, TEXTURE_TOLERANCE);
      case PIGMENT_LEOPARD:
        if ( !HAS_PIGMENT(PIGMENT_LEOPARD) ) break;
        return leopardTexture(p, textureNumbers[n], octaves, palette);
      case PIGMENT_MARBLE:
        if ( !HAS_PIGMENT(PIGMENT_MARBLE) ) break;
        return marbleTexture(p, textureNumbers[n], octaves, palette);
      case PIGMENT_ONION:
        if ( !HAS_PIGMENT(PIGMENT_ONION) ) break;
        return onionTexture(p, textureNumbers[n], octaves, palette);
      case PIGMENT_SPOTTED:
        if ( !HAS_PIGMENT(PIGMENT_SPOTTED) ) break;
        return spottedTexture(p, palette);
      case PIGMENT_WOOD:
        if ( !HAS_PIGMENT(PIGMENT_WOOD) ) break;
        return woodTexture(p, textureNumbers[n], octaves, palette);
    }
    return rvec4(0);
}

// `BumpNormalShader`, at a point p of the world
rvec3 bumpNormal(int layer, rvec3 normal, rvec3 p)
{
    int bump = textureIntegers[layer + LAYER_BUMP];
    if ( bump < 0 || BUMP_TYPES == 0u ) return normal;
    rvec3 q = toTexturePoint(textureIntegers[layer + LAYER_TRANSFORMATION], p);
    int parameter = textureIntegers[bump + 1];
    rvec3 n = readTextureNumbers3(textureIntegers[bump + 2]);
#define HAS_BUMP(TYPE) ((BUMP_TYPES & (1u << TYPE)) != 0u)
    switch ( textureIntegers[bump] ) {
      case BUMP_BUMPS:
        return HAS_BUMP(BUMP_BUMPS) ? bumpsBump(normal, q, n.x) : normal;
      case BUMP_DENTS:
        return HAS_BUMP(BUMP_DENTS) ? dentsBump(normal, q, n.x) : normal;
      case BUMP_IMAGE:
        return HAS_BUMP(BUMP_IMAGE) ? imageBump(normal, parameter, q, n.x, TEXTURE_TOLERANCE) : normal;
      case BUMP_RIPPLES:
        return HAS_BUMP(BUMP_RIPPLES) ? ripplesBump(normal, q, n.x, n.y, n.z, parameter) : normal;
      case BUMP_WAVES:
        return HAS_BUMP(BUMP_WAVES) ? wavesBump(normal, q, n.x, n.y, n.z, parameter) : normal;
      case BUMP_WRINKLES:
        return HAS_BUMP(BUMP_WRINKLES) ? wrinklesBump(normal, q, n.x) : normal;
    }
    return normal;
}

// Of a `material_map`
int selectMaterial(int material, rvec3 p)
{
    int count = textureIntegers[material + MATERIAL_VARIANT_COUNT];
    if ( count == 0 ) return material;
    int layer = textureIntegers[material + MATERIAL_LAYERS];
    int index = selectMappedMaterial(textureIntegers[material + MATERIAL_IMAGE],
        toTexturePoint(textureIntegers[layer + LAYER_TRANSFORMATION], p), count, TEXTURE_TOLERANCE);
    return textureIntegers[textureIntegers[material + MATERIAL_VARIANTS] + index];
}

#endif
