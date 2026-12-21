#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialLibrary.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"

/// The size of the test pattern of a texture that cannot be read
static const int TEST_PATTERN_SIZE = 64;

// The label types, as Java names its classes
static const char* const MATERIAL_TYPE =
    "vsdk.toolkit.environment.material.SimpleMaterial";
static const char* const COLOR_TYPE = "vsdk.toolkit.common.color.ColorRgb";
static const char* const INTEGER_TYPE = "java.lang.Integer";
static const char* const STRING_TYPE = "java.lang.String";
static const char* const IMAGE_TYPE = "vsdk.toolkit.media.Image";

/// Light green, with white highlights, as the materials of imported bodies
static SimpleMaterial defaultMaterial()
{
    return SimpleMaterial()
        .withAmbient(ColorRgb(0.2, 0.2, 0.2))
        .withDiffuse(ColorRgb(0.5, 0.9, 0.5))
        .withSpecular(ColorRgb(1, 1, 1))
        .withDoubleSided(true);
}

_Reader3dsMaterialLibrary::_Reader3dsMaterialLibrary(
    const TextureImages& textureImages, SimpleScene* scene) :
    textureImages(textureImages), scene(scene), materials(),
    textureFilenames(), images(), bumpMapReported(false),
    secondTextureReported(false)
{
}

_Reader3dsMaterialLibrary::~_Reader3dsMaterialLibrary()
{
    for ( long i = 0; i < materials.size(); i++ ) {
        delete materials.get(i);
    }
}

_Reader3dsMaterialLibrary::TextureImages
_Reader3dsMaterialLibrary::folderImages(const java::String& folder)
{
    return [folder](const java::String& filename) -> Image* {
        java::String path = folder + "/" + filename.toLowerCase();
        RGBImageUncompressed* image =
            ImagePersistence::importRGB(java::File(path));
        if ( image != nullptr && image->getXSize() > 0 &&
             image->getYSize() > 0 ) {
            return image;
        }
        delete image;
        Logger::reportMessage(java::String(), Logger::WARNING,
            "Reader3ds.loadImage", java::String("Cannot read the image \"") +
            path + "\", using a test pattern");
        RGBImageUncompressed* pattern = new RGBImageUncompressed();
        pattern->init(TEST_PATTERN_SIZE, TEST_PATTERN_SIZE);
        pattern->createTestPattern();
        return pattern;
    };
}

int _Reader3dsMaterialLibrary::read(const _Reader3dsChunk& materialChunk)
{
    SimpleMaterial material = SimpleMaterial().withDoubleSided(false);
    java::String textureFilename;
    PersistenceElement* data = materialChunk.data;
    bool more = false;

    PersistenceLabel* label = data->startLabel(MATERIAL_TYPE, "material");
    int status = materialChunk.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        PersistenceLabel* chunkLabel = data->startLabel(_Reader3dsChunk::TYPE,
            "chunk");
        _Reader3dsChunk chunk;
        status = materialChunk.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK ) {
            status = readProperty(chunk, &material, &textureFilename);
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( status == PERSISTENCE_OK ) {
            status = materialChunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    if ( status == PERSISTENCE_OK ) {
        materials.add(new SimpleMaterial(material));
        textureFilenames.add(textureFilename);
    }
    return status;
}

int _Reader3dsMaterialLibrary::readProperty(const _Reader3dsChunk& chunk,
                                            SimpleMaterial* material,
                                            java::String* textureFilename)
{
    int status = PERSISTENCE_OK;
    java::String name;
    ColorRgb color;
    int percentage = 0;

    switch ( chunk.id ) {
      case _Reader3dsChunk::ID_MATERIAL_NAME:
        status = readName(chunk, &name);
        *material = material->withName(name);
        break;
      case _Reader3dsChunk::ID_MATERIAL_AMBIENT:
        status = readColor(chunk, "ambient", &color);
        *material = material->withAmbient(color);
        break;
      case _Reader3dsChunk::ID_MATERIAL_DIFFUSE:
        status = readColor(chunk, "diffuse", &color);
        *material = material->withDiffuse(color);
        break;
      case _Reader3dsChunk::ID_MATERIAL_SPECULAR:
        status = readColor(chunk, "specular", &color);
        *material = material->withSpecular(color);
        break;
      case _Reader3dsChunk::ID_MATERIAL_SHININESS:
        status = readPercentage(chunk, "shininess", &percentage);
        *material = material->withPhongExponent(percentage);
        break;
      case _Reader3dsChunk::ID_MATERIAL_TRANSPARENCY:
        status = readPercentage(chunk, "transparency", &percentage);
        if ( percentage > 100 ) {
            percentage = 100;
        }
        if ( percentage > 0 ) {
            *material = material->withOpacity(1.0 - percentage / 100.0);
        }
        break;
      case _Reader3dsChunk::ID_MATERIAL_TWO_SIDED:
        *material = material->withDoubleSided(true);
        break;
      case _Reader3dsChunk::ID_MATERIAL_TEXTURE1:
        status = readMapFilename(chunk, textureFilename);
        break;
      case _Reader3dsChunk::ID_MATERIAL_BUMP_MAP:
        bumpMapReported = reportOnce(bumpMapReported, "bump maps");
        break;
      case _Reader3dsChunk::ID_MATERIAL_TEXTURE2:
        secondTextureReported = reportOnce(secondTextureReported,
            "second texture maps");
        break;
      default:
        break;
    }
    return status;
}

SimpleMaterial* _Reader3dsMaterialLibrary::material(
    const java::String& name) const
{
    int index = indexOf(name);
    return new SimpleMaterial(index >= 0 ? *materials.get(index) :
        defaultMaterial());
}

Image* _Reader3dsMaterialLibrary::texture(const java::String& name)
{
    int index = indexOf(name);
    if ( index < 0 || !textureImages ) {
        return nullptr;
    }
    const java::String& filename = textureFilenames.get(index);
    if ( filename.isEmpty() ) {
        return nullptr;
    }
    if ( !images.containsKey(filename) ) {
        Image* image = textureImages.apply(filename);
        if ( image != nullptr ) {
            scene->addImage(image);
        }
        images.put(filename, image);
    }
    return *images.get(filename);
}

int _Reader3dsMaterialLibrary::indexOf(const java::String& name) const
{
    for ( long i = 0; i < materials.size(); i++ ) {
        if ( name.equals(materials.get(i)->getName()) ) {
            return (int)i;
        }
    }
    return -1;
}

bool _Reader3dsMaterialLibrary::reportOnce(bool reported, const char* feature)
{
    if ( !reported ) {
        Logger::reportMessage(java::String(), Logger::WARNING,
            "Reader3ds.read", java::String("The ") + feature +
            " of the materials are not imported.");
    }
    return true;
}

int _Reader3dsMaterialLibrary::readName(const _Reader3dsChunk& chunk,
                                        java::String* outName)
{
    PersistenceLabel* label = chunk.data->startLabel(STRING_TYPE, "name");
    int status = chunk.data->readAsciiString(outName);
    chunk.data->endLabel(label);
    return status;
}

/// Color of a color chunk: black when it has no color sub-chunk
int _Reader3dsMaterialLibrary::readColor(const _Reader3dsChunk& colorChunk,
                                         const char* role, ColorRgb* outColor)
{
    PersistenceElement* data = colorChunk.data;
    bool more = false;

    *outColor = ColorRgb();
    PersistenceLabel* label = data->startLabel(COLOR_TYPE, role);
    int status = colorChunk.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        PersistenceLabel* chunkLabel = data->startLabel(_Reader3dsChunk::TYPE,
            "chunk");
        _Reader3dsChunk chunk;
        status = colorChunk.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK &&
             chunk.id == _Reader3dsChunk::ID_COLOR_BYTES ) {
            int rgb[3] = {0, 0, 0};
            PersistenceLabel* l = data->startLabel(COLOR_TYPE, "color");
            for ( int i = 0; i < 3 && status == PERSISTENCE_OK; i++ ) {
                status = data->readUInt8(&rgb[i]);
            }
            data->endLabel(l);
            *outColor = ColorRgb(rgb[0] / 255.0, rgb[1] / 255.0,
                rgb[2] / 255.0);
        }
        else if ( status == PERSISTENCE_OK &&
                  chunk.id == _Reader3dsChunk::ID_COLOR_FLOAT ) {
            float rgb[3] = {0, 0, 0};
            PersistenceLabel* l = data->startLabel(COLOR_TYPE, "color");
            for ( int i = 0; i < 3 && status == PERSISTENCE_OK; i++ ) {
                status = data->readFloat32LE(&rgb[i]);
            }
            data->endLabel(l);
            *outColor = ColorRgb(rgb[0], rgb[1], rgb[2]);
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( status == PERSISTENCE_OK ) {
            status = colorChunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return status;
}

/// Percentage of a chunk: 0 when it has no percentage sub-chunk
int _Reader3dsMaterialLibrary::readPercentage(
    const _Reader3dsChunk& percentageChunk, const char* role,
    int* outPercentage)
{
    PersistenceElement* data = percentageChunk.data;
    bool more = false;

    *outPercentage = 0;
    PersistenceLabel* label = data->startLabel(INTEGER_TYPE, role);
    int status = percentageChunk.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        PersistenceLabel* chunkLabel = data->startLabel(_Reader3dsChunk::TYPE,
            "chunk");
        _Reader3dsChunk chunk;
        status = percentageChunk.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK &&
             chunk.id == _Reader3dsChunk::ID_PERCENTAGE ) {
            PersistenceLabel* l = data->startLabel(INTEGER_TYPE,
                "percentage");
            status = data->readUInt16LE(outPercentage);
            data->endLabel(l);
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( status == PERSISTENCE_OK ) {
            status = percentageChunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return status;
}

int _Reader3dsMaterialLibrary::readMapFilename(
    const _Reader3dsChunk& mapChunk, java::String* outFilename)
{
    PersistenceElement* data = mapChunk.data;
    bool more = false;

    *outFilename = java::String();
    PersistenceLabel* label = data->startLabel(IMAGE_TYPE, "textureMap");
    int status = mapChunk.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        PersistenceLabel* chunkLabel = data->startLabel(_Reader3dsChunk::TYPE,
            "chunk");
        _Reader3dsChunk chunk;
        status = mapChunk.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK &&
             chunk.id == _Reader3dsChunk::ID_MATERIAL_MAP_FILENAME ) {
            PersistenceLabel* l = data->startLabel(STRING_TYPE, "filename");
            status = data->readAsciiString(outFilename);
            data->endLabel(l);
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        data->endLabel(chunkLabel);
        if ( status == PERSISTENCE_OK ) {
            status = mapChunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return status;
}
