#ifndef ___READER_3DS_MAT_LIBRARY__
#define ___READER_3DS_MAT_LIBRARY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "java/util/function/Function.h"

class ColorRgb;
class Image;
class SimpleMaterial;
class SimpleScene;
class _Reader3dsChunk;

/**
The materials of a 3DS file, read from its `_Reader3dsChunk::ID_MATERIAL`
chunks, and the images of their texture maps, which are asked for the first
time a mesh uses them.

C++ port of Java's `vsdk.toolkit.io.geometry._Reader3dsMaterialLibrary`.
C++ port notes: the operations answer a `PersistenceStatus` (Java throws an
`IOException`); the library owns its materials and gives copies of them;
the images of the texture maps are given to the scene, which owns them
(`SimpleScene::addImage`).
*/
class _Reader3dsMaterialLibrary {
public:
    /// Gives the image of a texture map from the name of its file, or null
    typedef java::Function<const java::String&, Image*> TextureImages;

    /**
    @param textureImages gives a new image of a texture map from the name of
    its file; empty for no textures
    @param scene receives the images of the texture maps
    */
    _Reader3dsMaterialLibrary(const TextureImages& textureImages,
                              SimpleScene* scene);
    ~_Reader3dsMaterialLibrary();

    /**
    The images of the folder of a file. Texture maps of 3DS files name their
    images in upper case, as DOS did; the images are looked for in lower
    case. An image that cannot be read is replaced by a test pattern.
    */
    static TextureImages folderImages(const java::String& folder);

    int read(const _Reader3dsChunk& materialChunk);

    /// A copy of the material with the name, or of the default material
    SimpleMaterial* material(const java::String& name) const;

    /// The texture image of the material with the name, or null
    Image* texture(const java::String& name);

private:
    TextureImages textureImages;
    SimpleScene* scene;
    java::ArrayList<SimpleMaterial*> materials;
    java::ArrayList<java::String> textureFilenames;
    java::HashMap<java::String, Image*> images;
    bool bumpMapReported;
    bool secondTextureReported;

    _Reader3dsMaterialLibrary(const _Reader3dsMaterialLibrary& other);
    _Reader3dsMaterialLibrary& operator=(const _Reader3dsMaterialLibrary&);

    int readProperty(const _Reader3dsChunk& chunk, SimpleMaterial* material,
                     java::String* textureFilename);
    int indexOf(const java::String& name) const;
    bool reportOnce(bool reported, const char* feature);
    static int readName(const _Reader3dsChunk& chunk, java::String* outName);
    static int readColor(const _Reader3dsChunk& colorChunk, const char* role,
                         ColorRgb* outColor);
    static int readPercentage(const _Reader3dsChunk& percentageChunk,
                              const char* role, int* outPercentage);
    static int readMapFilename(const _Reader3dsChunk& mapChunk,
                               java::String* outFilename);
};

#endif
