#include "java/io/BufferedReader.h"
#include "java/io/FileReader.h"
#include "java/io/IOException.h"
#include "java/lang/Double.h"
#include "java/lang/Exception.h"
#include "java/lang/NumberFormatException.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/io/geometry/obj/ReaderObj.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjLines.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjMaterialLibrary.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjMeshBuilder.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjVertex.h"

/** The state of a read. */
class _ReaderObjReading {
  public:
    java::String path;
    java::ArrayList<Vector3Dd> positions;
    java::ArrayList<Vector3Dd> normals;
    java::ArrayList<Vector3Dd> textureCoordinates;
    java::HashMap<java::String, Image*> textures;
    TriangleMeshGroup* group;
    _ReaderObjMaterialLibrary materials;
    _ReaderObjMeshBuilder object;

    explicit _ReaderObjReading(const java::String& path)
        : path(path), group(new TriangleMeshGroup()), object("OBJ_default_material")
    {
    }

    /** Adds the mesh of the object, if it has triangles. */
    void endObject()
    {
        if ( positions.size() == 0 ) {
            return;
        }
        object.useFirstMaterialOf(materials);
        TriangleMesh mesh = object.build(positions, normals, textureCoordinates);
        if ( mesh.getNumVertices() > 0 ) {
            group->addMesh(mesh);
        }
        else {
            // Nobody else references the materials built for it
            mesh.setOwnsMaterials(true);
        }
    }
};

/** The file of the name beside the file of the path. */
static java::String sibling(const java::String& path, const java::String& name)
{
    int end = path.lastIndexOf('/');
    if ( path.lastIndexOf('\\') > end ) {
        end = path.lastIndexOf('\\');
    }
    return path.substring(0, end + 1) + name;
}

/** The name after the keyword. */
static java::String argument(const java::ArrayList<java::String>& tokens, const java::String& line)
{
    return _ReaderObjLines::token(tokens, 1, line);
}

/**
The texture of a file beside the OBJ file, read once; null for `(null)` and
for files that cannot be read.
*/
static Image* texture(_ReaderObjReading& reading, const java::String& name)
{
    if ( !reading.textures.containsKey(name) ) {
        Image* texture = 0;
        if ( !name.equals("(null)") ) {
            try {
                texture = ImagePersistence::importRGBA(java::File(sibling(reading.path, name)));
            }
            catch ( const java::Exception& ) {
                texture = 0;
            }
        }
        reading.textures.put(name, texture);
    }
    return *reading.textures.get(name);
}

/** The vector of the first numbers after the keyword; 0 for the rest. */
static Vector3Dd vector(const java::ArrayList<java::String>& tokens, int count,
                        const java::String& line)
{
    double values[3] = {0.0, 0.0, 0.0};
    for ( int i = 0; i < count; i++ ) {
        java::String text = _ReaderObjLines::token(tokens, i + 1, line);
        try {
            values[i] = java::Double::parseDouble(text);
        }
        catch ( const java::NumberFormatException& ) {
            throw _ReaderObjLines::malformed(line);
        }
    }
    if ( count < 3 && tokens.size() > 3 ) {
        try {
            values[2] = java::Double::parseDouble(tokens.get(3));
        }
        catch ( const java::NumberFormatException& ) {
            values[2] = 0.0;
        }
    }
    return Vector3Dd(values[0], values[1], values[2]);
}

static void readLine(_ReaderObjReading& reading, const java::ArrayList<java::String>& tokens,
                     const java::String& line)
{
    const java::String& keyword = tokens.get(0);
    if ( keyword.equals("v") ) {
        reading.positions.add(vector(tokens, 3, line));
    }
    else if ( keyword.equals("vn") ) {
        reading.normals.add(vector(tokens, 3, line));
    }
    else if ( keyword.equals("vt") ) {
        reading.textureCoordinates.add(vector(tokens, 2, line));
    }
    else if ( keyword.equals("f") ) {
        java::ArrayList<_ReaderObjVertex> corners;
        for ( long int i = 1; i < tokens.size(); i++ ) {
            corners.add(_ReaderObjVertex::parse(tokens.get(i)));
        }
        reading.object.addPolygon(corners);
    }
    else if ( keyword.equals("mtllib") ) {
        reading.materials =
            _ReaderObjMaterialLibrary::read(sibling(reading.path, argument(tokens, line)));
    }
    else if ( keyword.equals("usemtl") ) {
        reading.object.useMaterial(reading.materials.get(argument(tokens, line)));
    }
    else if ( keyword.equals("usemap") ) {
        reading.object.useTexture(texture(reading, argument(tokens, line)));
    }
    else if ( keyword.equals("o") || keyword.equals("g") ) {
        java::String name = tokens.size() > 1 ? tokens.get(1) : reading.object.getName();
        if ( reading.positions.size() == 0 ) {
            // Before the first position, the object only gets a name
            reading.object.setName(name);
        }
        else {
            reading.endObject();
            reading.object = _ReaderObjMeshBuilder(name);
        }
    }
    // comments, smoothing groups and other statements are not used
}

/** @throws java::IOException as importEnvironment */
static TriangleMeshGroup* read(const java::File& file)
{
    if ( !file.isFile() || !file.canRead() ) {
        throw java::IOException(java::String("OBJ file \"") + file.getPath() +
                                "\" cannot be read");
    }
    _ReaderObjReading reading(file.getPath());
    try {
        java::FileReader fileReader(file);
        java::BufferedReader input(&fileReader);
        java::String line;
        while ( input.readLine(line) ) {
            java::ArrayList<java::String> tokens = _ReaderObjLines::tokens(line);
            if ( tokens.size() > 0 ) {
                readLine(reading, tokens, line);
            }
        }
        input.close();
        reading.endObject();
    }
    catch ( ... ) {
        reading.group->takeOwnershipOfMeshResources();
        delete reading.group;
        throw;
    }
    // The materials and textures built for the meshes go with the group
    reading.group->takeOwnershipOfMeshResources();
    return reading.group;
}

static SimpleMaterial defaultMaterial()
{
    return SimpleMaterial()
        .withAmbient(ColorRgb(0.2, 0.2, 0.2))
        .withDiffuse(ColorRgb(0.5, 0.9, 0.5))
        .withSpecular(ColorRgb(1, 1, 1))
        .withDoubleSided(false);
}

void ReaderObj::importEnvironment(const java::File& sceneFile, SimpleScene* scene)
{
    if ( scene == 0 ) {
        return;
    }
    // Read first: nothing is left to release when the file is broken
    TriangleMeshGroup* group = read(sceneFile);
    SimpleBody* body = new SimpleBody();
    body->setGeometry(group);
    body->setPosition(Vector3Dd());
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(new SimpleMaterial(defaultMaterial()));
    scene->getSimpleBodies().add(body);
}
