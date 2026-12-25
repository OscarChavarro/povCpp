#ifndef POVRAY_SURFACES_GLSL
#define POVRAY_SURFACES_GLSL

#include "povrayBodies.glsl"
#include "povrayMaterials.glsl"

// Queries over the scene, and the header of the tables that `VulkanPovrayMaterials`
// writes after the one of the solid textures:
//   number of lights, place of their numbers (13 each: position, color, axis
//   of a spot light or zero, coefficient, radius, falloff, 1 for a spot
//   light), options, greatest level of the rays, place of the camera (eye,
//   direction, right, up), place of the fog (color, distance) and of the
//   index of refraction of the atmosphere
//
// The appearance of a body is the place in textureIntegers[] of: material, 1
// without shadow, transformation from the world to the space of its texture,
// quick color of the object (place of 4 numbers) or -1

const int SCENE_LIGHT_COUNT = 6;
const int SCENE_LIGHTS = 7;
const int SCENE_OPTIONS = 8;
const int SCENE_MAXIMUM_LEVEL = 9;
const int SCENE_CAMERA = 10;
const int SCENE_ATMOSPHERE = 11;
const int LIGHT_SIZE = 13;

const int OPTION_LIGHTING = 1;
const int OPTION_SHADOWS = 2;
const int OPTION_TEXTURES = 4;
const int OPTION_FILTERED_SHADOWS = 8;
const int OPTION_REFRACTION = 16;
const int OPTION_BUMPS = 32;
const int OPTION_REFLECTION = 64;

bool hasOption(int option)
{
    return (textureIntegers[SCENE_OPTIONS] & option) != 0;
}

const int APPEARANCE_MATERIAL = 0;
const int APPEARANCE_WITHOUT_SHADOW = 1;
const int APPEARANCE_TRANSFORMATION = 2;
const int APPEARANCE_COLOR = 3;

const real SHADOW_TOLERANCE = real(0.05LF);
const real MINIMUM_FILTER = real(0.01LF);
// Of two surfaces at one distance the first one of the scene is seen, and the
// rounding must not decide it
const real TIE = real(16.0) * REAL_EPSILON;

rvec4 evaluateLayerColor(int layer, int appearance, rvec3 p)
{
    if ( hasOption(OPTION_TEXTURES) ) {
        return evaluatePigment(textureIntegers[layer + LAYER_PIGMENT],
            toTexturePoint(textureIntegers[layer + LAYER_TRANSFORMATION], p));
    }
    int color = textureIntegers[layer + LAYER_QUICK_COLOR];
    if ( color < 0 ) color = textureIntegers[appearance + APPEARANCE_COLOR];
    return color < 0 ? rvec4(0.5, 0.5, 0.5, 0) : readTextureNumbers4(color);
}

// Light that passes through a surface, of `RayShaderPipeline::shadeSurface`
rvec3 filterShadow(int body, rvec3 p)
{
    int appearance = bodyRecords[body].appearance;
    rvec3 q = toTexturePoint(textureIntegers[appearance + APPEARANCE_TRANSFORMATION], p);
    int material = selectMaterial(textureIntegers[appearance + APPEARANCE_MATERIAL], q);
    int layer = textureIntegers[material + MATERIAL_LAYERS];
    int end = layer + LAYER_SIZE * textureIntegers[material + MATERIAL_LAYER_COUNT];
    rvec4 colorFilter = rvec4(1);
    for ( ; layer < end && colorFilter.a > MINIMUM_FILTER; layer += LAYER_SIZE ) {
        colorFilter *= evaluateLayerColor(layer, appearance, q);
    }
    if ( colorFilter.a < MINIMUM_FILTER ) return rvec3(0);
    real refraction = textureNumbers[textureIntegers[material + MATERIAL_NUMBERS] + 1];
    return colorFilter.rgb * colorFilter.a * (refraction > real(0) ? refraction : real(1.0));
}

// Tests a body in a walk of `traverseScene`: true when nothing remains of the
// light. The compiler of the device copies the functions where they are
// called, so both queries share the calls
bool testBody(bool isShadow, int body, rvec3 o, rvec3 d, inout real best, inout rvec3 light, inout BodyHit nearest)
{
    BodyRecord record = bodyRecords[body];
    if ( isShadow && textureIntegers[record.appearance + APPEARANCE_WITHOUT_SHADOW] != 0 ) return false;
    real last = isShadow ? SHADOW_TOLERANCE : real(0);
    real end = isShadow ? best - SMALL_TOLERANCE : best + best * TIE;
    for ( int i = 0; i < MAXIMUM_TESTED_CROSSINGS; i++ ) {
        BodyHit hit;
        if ( !intersectBody(body, o, d, last, end, hit) ) return false;
        if ( !isShadow && nearest.body >= 0 && hit.hit.t > best - best * TIE && body > nearest.body ) return false;
        if ( i == 0 && !crossesBoundingShapes(integers[record.csg + BOUNDING_SHAPES], o, d) ) return false;
        if ( !isShadow ) {
            best = hit.hit.t;
            nearest = hit;
            return false;
        }
        if ( !hasOption(OPTION_FILTERED_SHADOWS) ||
            textureIntegers[textureIntegers[record.appearance + APPEARANCE_MATERIAL] + MATERIAL_IS_OPAQUE] != 0 ) {
            return true;
        }
        light *= filterShadow(body, o + hit.hit.t * d);
        if ( all(lessThan(light, rvec3(MINIMUM_FILTER))) ) return true;
        last = hit.hit.t;
    }
    return false;
}

// One walk for both queries: the nearest body of a ray, or the light that
// arrives from `lightDistance`. Returns whether something was hit, or
// whether the light was blocked
bool traverseScene(bool isShadow, rvec3 o, rvec3 d, real lightDistance, inout rvec3 light, inout BodyHit nearest)
{
    real best = isShadow ? lightDistance : MAXIMUM_DISTANCE;
    nearest.body = -1;
    beginBoundingTests();
    int entry = integers[2];
    int end = entry + integers[3];
    int stack[HIERARCHY_STACK_SIZE];
    int stackSize = 0;
    rvec3 inverse = inverseDirection(d);
    if ( integers[1] >= 0 ) stack[stackSize++] = integers[1];
    while ( true ) {
        for ( ; entry < end; entry++ ) {
            if ( testBody(isShadow, integers[entry], o, d, best, light, nearest) ) return true;
        }
        int node = -1;
        while ( node < 0 ) {
            if ( stackSize == 0 ) return nearest.body >= 0;
            node = stack[--stackSize];
            if ( enterNode(node, o, inverse, real(0), best) == REAL_MAX ) node = -1;
        }
        while ( hierarchyNodes[node].count == 0 ) {
            int first = hierarchyNodes[node].leftOrFirst;
            real a = enterNode(first, o, inverse, real(0), best);
            real b = enterNode(first + 1, o, inverse, real(0), best);
            if ( min(a, b) == REAL_MAX ) break;
            node = b < a ? first + 1 : first;
            if ( max(a, b) < REAL_MAX && stackSize < HIERARCHY_STACK_SIZE ) stack[stackSize++] = 2 * first + 1 - node;
        }
        entry = hierarchyNodes[node].leftOrFirst;
        end = entry + hierarchyNodes[node].count;
    }
    return false;
}

#endif
