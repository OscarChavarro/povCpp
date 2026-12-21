#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/max3ds/Reader3ds.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMeshBuilder.h"

// The label types, as Java names its classes
static const char* const SCENE_TYPE =
    "vsdk.toolkit.environment.scene.SimpleScene";
static const char* const BODY_TYPE =
    "vsdk.toolkit.environment.scene.SimpleBody";

/// Light green, with white highlights, as the materials of imported bodies
static SimpleMaterial* defaultMaterial()
{
    return new SimpleMaterial(SimpleMaterial()
        .withAmbient(ColorRgb(0.2, 0.2, 0.2))
        .withDiffuse(ColorRgb(0.5, 0.9, 0.5))
        .withSpecular(ColorRgb(1, 1, 1))
        .withDoubleSided(true));
}

/// A body with the geometry at the origin, without rotation
static SimpleBody* importedBody(TriangleMesh* mesh, const java::String& name)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(mesh);
    body->setPosition(Vector3Dd());
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(defaultMaterial());
    body->setName(name);
    return body;
}

Reader3ds::Reader3ds() : readStatus(PERSISTENCE_OK), readProblem()
{
}

int Reader3ds::getReadStatus() const
{
    return readStatus;
}

const java::String& Reader3ds::getReadProblem() const
{
    return readProblem;
}

void Reader3ds::fail(int status, const java::String& problem)
{
    readStatus = status;
    readProblem = problem;
}

bool Reader3ds::importEnvironment(PersistenceElement* source,
                                  const java::String& pathname,
                                  const java::String& sourcename,
                                  SimpleScene* inoutSimpleScene)
{
    return read(source, sourcename,
        _Reader3dsMaterialLibrary::folderImages(pathname), inoutSimpleScene);
}

bool Reader3ds::read(PersistenceElement* source,
                     const java::String& sourceName,
                     const TextureImages& textures,
                     SimpleScene* inoutSimpleScene)
{
    _Reader3dsMaterialLibrary materials(textures, inoutSimpleScene);
    _Reader3dsChunk main;
    java::String problem;

    fail(PERSISTENCE_OK, java::String());
    PersistenceLabel* label = source->startLabel(_Reader3dsChunk::TYPE,
        "chunk");
    int status = _Reader3dsChunk::readMain(source, &main);
    if ( status == PERSISTENCE_OK && main.id != _Reader3dsChunk::ID_MAIN ) {
        status = _Reader3dsChunk::FORMAT_ERROR;
        problem = java::String("\"") + sourceName +
            "\" is not a 3DS format file, doesn't start with 0x4D4D " +
            "header chunk.";
    }
    if ( status == PERSISTENCE_OK ) {
        status = readMain(main, &materials, inoutSimpleScene, &problem);
    }
    if ( status == PERSISTENCE_OK ) {
        status = main.skipRest();
    }
    source->endLabel(label);
    if ( status == _Reader3dsChunk::FORMAT_ERROR ) {
        fail(PERSISTENCE_OK, problem);
        return false;
    }
    if ( status == PERSISTENCE_END_OF_STREAM ) {
        fail(status, java::String("3DS data \"") + sourceName +
            "\" end before their chunks");
        return false;
    }
    if ( status != PERSISTENCE_OK ) {
        fail(status, java::String("3DS data \"") + sourceName +
            "\" cannot be read");
        return false;
    }
    return true;
}

int Reader3ds::readMain(const _Reader3dsChunk& main,
                        _Reader3dsMaterialLibrary* materials,
                        SimpleScene* scene, java::String* outProblem)
{
    PersistenceElement* data = main.data;
    bool more = false;

    PersistenceLabel* label = data->startLabel(SCENE_TYPE, "scene");
    int status = main.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        PersistenceLabel* l = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        _Reader3dsChunk chunk;
        status = main.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK &&
             chunk.id == _Reader3dsChunk::ID_MESH ) {
            status = readMesh(chunk, materials, scene, outProblem);
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        data->endLabel(l);
        if ( status == PERSISTENCE_OK ) {
            status = main.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return status;
}

int Reader3ds::readMesh(const _Reader3dsChunk& mesh,
                        _Reader3dsMaterialLibrary* materials,
                        SimpleScene* scene, java::String* outProblem)
{
    PersistenceElement* data = mesh.data;
    bool more = false;

    PersistenceLabel* label = data->startLabel(SCENE_TYPE, "editor");
    int status = mesh.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        PersistenceLabel* l = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        _Reader3dsChunk chunk;
        status = mesh.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK &&
             chunk.id == _Reader3dsChunk::ID_MATERIAL ) {
            status = materials->read(chunk);
        }
        else if ( status == PERSISTENCE_OK &&
                  chunk.id == _Reader3dsChunk::ID_OBJECT_BLOCK ) {
            status = readObjectBlock(chunk, materials, scene, outProblem);
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        data->endLabel(l);
        if ( status == PERSISTENCE_OK ) {
            status = mesh.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return status;
}

/// An object block is a name followed by the chunks of the object
int Reader3ds::readObjectBlock(const _Reader3dsChunk& objectBlock,
                               _Reader3dsMaterialLibrary* materials,
                               SimpleScene* scene, java::String* outProblem)
{
    PersistenceElement* data = objectBlock.data;
    java::String name;
    bool more = false;

    PersistenceLabel* label = data->startLabel(BODY_TYPE, "object");
    int status = data->readAsciiString(&name);
    if ( status == PERSISTENCE_OK ) {
        status = objectBlock.hasSubChunk(&more);
    }
    while ( status == PERSISTENCE_OK && more ) {
        PersistenceLabel* l = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        _Reader3dsChunk chunk;
        status = objectBlock.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK &&
             chunk.id == _Reader3dsChunk::ID_TRIANGLE_MESH ) {
            TriangleMesh* mesh = new TriangleMesh();
            status = _Reader3dsMeshBuilder::read(chunk, materials, mesh,
                outProblem);
            if ( status == PERSISTENCE_OK ) {
                scene->getSimpleBodies().add(importedBody(mesh, name));
            }
            else {
                delete mesh;
            }
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        data->endLabel(l);
        if ( status == PERSISTENCE_OK ) {
            status = objectBlock.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return status;
}
