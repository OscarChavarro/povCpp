#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialLibrary.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMeshBuilder.h"
#include "vsdk/toolkit/media/Image.h"

// The label types, as Java names its classes
static const char* const TRIANGLE_MESH_TYPE =
    "vsdk.toolkit.environment.geometry.surface.TriangleMesh";
static const char* const VECTOR3_TYPE =
    "vsdk.toolkit.common.linealAlgebra.Vector3Dd";
static const char* const VECTOR3_ARRAY_TYPE =
    "vsdk.toolkit.common.linealAlgebra.Vector3Dd[]";
static const char* const VECTOR2_TYPE =
    "vsdk.toolkit.common.linealAlgebra.Vector2Dd";
static const char* const VECTOR2_ARRAY_TYPE =
    "vsdk.toolkit.common.linealAlgebra.Vector2Dd[]";
static const char* const INT_ARRAY_TYPE = "int[]";
static const char* const INT_MATRIX_TYPE = "int[][]";

_Reader3dsMeshBuilder::_Reader3dsMeshBuilder() :
    positions(), uvs(), triangles(), mappings()
{
}

int _Reader3dsMeshBuilder::read(const _Reader3dsChunk& meshChunk,
                                _Reader3dsMaterialLibrary* materials,
                                TriangleMesh* outMesh, java::String* outProblem)
{
    _Reader3dsMeshBuilder builder;
    PersistenceElement* data = meshChunk.data;
    bool more = false;

    PersistenceLabel* label = data->startLabel(TRIANGLE_MESH_TYPE,
        "triangleMesh");
    int status = meshChunk.hasSubChunk(&more);
    while ( status == PERSISTENCE_OK && more ) {
        PersistenceLabel* l = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        _Reader3dsChunk chunk;
        status = meshChunk.nextSubChunk(&chunk);
        if ( status == PERSISTENCE_OK ) {
            switch ( chunk.id ) {
              case _Reader3dsChunk::ID_VERTEX_LIST:
                status = readVertices(chunk, &builder.positions);
                break;
              case _Reader3dsChunk::ID_MAP_LIST:
                status = readTexCoords(chunk, &builder.uvs);
                break;
              case _Reader3dsChunk::ID_TRIANGLE_LIST:
                status = builder.readTriangleList(chunk);
                break;
              default:
                break;
            }
        }
        if ( status == PERSISTENCE_OK ) {
            status = chunk.skipRest();
        }
        data->endLabel(l);
        if ( status == PERSISTENCE_OK ) {
            status = meshChunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    return builder.build(materials, outMesh, outProblem);
}

/// A count, and that many vertices of three coordinates
int _Reader3dsMeshBuilder::readVertices(const _Reader3dsChunk& chunk,
                                        java::ArrayList<double>* outPositions)
{
    PersistenceElement* data = chunk.data;
    int count = 0;

    PersistenceLabel* label = data->startLabel(VECTOR3_ARRAY_TYPE, "vertices");
    int status = data->readUInt16LE(&count);
    outPositions->clear();
    if ( status == PERSISTENCE_OK ) {
        outPositions->ensureCapacity(3L * count);
    }
    for ( int i = 0; i < count && status == PERSISTENCE_OK; i++ ) {
        PersistenceLabel* l = data->startLabel(VECTOR3_TYPE, "vertex");
        for ( int k = 0; k < 3 && status == PERSISTENCE_OK; k++ ) {
            float value = 0;
            status = data->readFloat32LE(&value);
            outPositions->add(value);
        }
        data->endLabel(l);
    }
    data->endLabel(label);
    return status;
}

/// A count, and that many texture coordinates (u, v)
int _Reader3dsMeshBuilder::readTexCoords(const _Reader3dsChunk& chunk,
                                         java::ArrayList<double>* outUvs)
{
    PersistenceElement* data = chunk.data;
    int count = 0;

    PersistenceLabel* label = data->startLabel(VECTOR2_ARRAY_TYPE,
        "texCoords");
    int status = data->readUInt16LE(&count);
    outUvs->clear();
    if ( status == PERSISTENCE_OK ) {
        outUvs->ensureCapacity(2L * count);
    }
    for ( int i = 0; i < count && status == PERSISTENCE_OK; i++ ) {
        PersistenceLabel* l = data->startLabel(VECTOR2_TYPE, "texCoord");
        for ( int k = 0; k < 2 && status == PERSISTENCE_OK; k++ ) {
            float value = 0;
            status = data->readFloat32LE(&value);
            outUvs->add(value);
        }
        data->endLabel(l);
    }
    data->endLabel(label);
    return status;
}

/**
A count, that many faces (three vertex indices and a word of flags, which is
ignored) and the sub-chunks that give the material of the faces.
*/
int _Reader3dsMeshBuilder::readTriangleList(const _Reader3dsChunk& chunk)
{
    PersistenceElement* data = chunk.data;
    bool more = false;

    PersistenceLabel* label = data->startLabel(INT_MATRIX_TYPE, "faces");
    int status = readFaces(chunk);
    if ( status == PERSISTENCE_OK ) {
        status = chunk.hasSubChunk(&more);
    }
    while ( status == PERSISTENCE_OK && more ) {
        PersistenceLabel* l = data->startLabel(_Reader3dsChunk::TYPE, "chunk");
        _Reader3dsChunk subChunk;
        status = chunk.nextSubChunk(&subChunk);
        if ( status == PERSISTENCE_OK &&
             subChunk.id == _Reader3dsChunk::ID_MATERIAL_MAPPING_TABLE ) {
            _Reader3dsMaterialMapping mapping;
            status = _Reader3dsMaterialMapping::read(subChunk, &mapping);
            if ( status == PERSISTENCE_OK ) {
                mappings.add(mapping);
            }
        }
        if ( status == PERSISTENCE_OK ) {
            status = subChunk.skipRest();
        }
        data->endLabel(l);
        if ( status == PERSISTENCE_OK ) {
            status = chunk.hasSubChunk(&more);
        }
    }
    data->endLabel(label);
    return status;
}

int _Reader3dsMeshBuilder::readFaces(const _Reader3dsChunk& chunk)
{
    PersistenceElement* data = chunk.data;
    int count = 0;

    int status = data->readUInt16LE(&count);
    triangles.clear();
    if ( status == PERSISTENCE_OK ) {
        triangles.ensureCapacity(3L * count);
    }
    for ( int i = 0; i < count && status == PERSISTENCE_OK; i++ ) {
        PersistenceLabel* l = data->startLabel(INT_ARRAY_TYPE, "face");
        for ( int k = 0; k < 3 && status == PERSISTENCE_OK; k++ ) {
            int index = 0;
            status = data->readUInt16LE(&index);
            triangles.add(index);
        }
        int flags = 0;
        if ( status == PERSISTENCE_OK ) {
            status = data->readUInt16LE(&flags);
        }
        data->endLabel(l);
    }
    return status;
}

int _Reader3dsMeshBuilder::build(_Reader3dsMaterialLibrary* materials,
                                 TriangleMesh* mesh, java::String* outProblem)
{
    int numVertices = (int)(positions.size() / 3);

    mesh->initVertexPositionsArray(numVertices);
    mesh->initVertexNormalsArray();
    mesh->initVertexUvsArray();
    java::ArrayList<double>& meshPositions = mesh->getVertexPositions();
    for ( long i = 0; i < 3L * numVertices; i++ ) {
        meshPositions.set(i, positions.get(i));
    }
    java::ArrayList<double>& meshUvs = mesh->getVertexUvs();
    for ( long i = 0; i < uvs.size() && i < 2L * numVertices; i++ ) {
        meshUvs.set(i, uvs.get(i));
    }
    if ( mappedTriangles() == 0 ) {
        setTriangles(mesh, triangles);
    }
    else {
        int status = setTrianglesByMaterial(mesh, materials, outProblem);
        if ( status != PERSISTENCE_OK ) {
            return status;
        }
    }
    mesh->calculateNormals();
    return PERSISTENCE_OK;
}

int _Reader3dsMeshBuilder::mappedTriangles() const
{
    int count = 0;
    for ( long i = 0; i < mappings.size(); i++ ) {
        count += (int)mappings.get(i).triangles.size();
    }
    return count;
}

void _Reader3dsMeshBuilder::setTriangles(TriangleMesh* mesh,
                                         const java::ArrayList<int>& indexes)
{
    mesh->initTriangleArrays((int)(indexes.size() / 3));
    java::ArrayList<int>& meshIndexes = mesh->getTriangleIndexes();
    for ( long i = 0; i < indexes.size(); i++ ) {
        meshIndexes.set(i, indexes.get(i));
    }
}

/**
Orders the triangles by material, as the mappings list them, with a material
and texture range for each mapping. Triangles that no mapping lists are left
out.
*/
int _Reader3dsMeshBuilder::setTrianglesByMaterial(
    TriangleMesh* mesh, _Reader3dsMaterialLibrary* materials,
    java::String* outProblem)
{
    long numMappings = mappings.size();
    long numTriangles = triangles.size() / 3;
    java::ArrayList<int> ordered;
    java::ArrayList<SimpleMaterial*> meshMaterials;
    java::ArrayList<Image*> textures;
    java::ArrayList< java::ArrayList<int> > materialRanges;
    java::ArrayList< java::ArrayList<int> > textureRanges;
    int end = 0;

    ordered.ensureCapacity(3L * mappedTriangles());
    for ( long i = 0; i < numMappings; i++ ) {
        const _Reader3dsMaterialMapping& mapping = mappings.get(i);
        meshMaterials.add(materials->material(mapping.materialName));
        Image* texture = materials->texture(mapping.materialName);
        textures.add(texture);
        for ( long j = 0; j < mapping.triangles.size(); j++ ) {
            int triangle = mapping.triangles.get(j);
            if ( triangle >= numTriangles ) {
                for ( long k = 0; k < meshMaterials.size(); k++ ) {
                    delete meshMaterials.get(k);
                }
                *outProblem = java::String("3DS material \"") +
                    mapping.materialName + "\" uses triangle " +
                    java::String::valueOf(triangle) + " of a mesh with " +
                    java::String::valueOf(numTriangles);
                return _Reader3dsChunk::FORMAT_ERROR;
            }
            for ( int k = 0; k < 3; k++ ) {
                ordered.add(triangles.get(3L * triangle + k));
            }
            end++;
        }
        java::ArrayList<int> materialRange;
        materialRange.add(end);
        materialRange.add((int)i);
        materialRanges.add(materialRange);
        java::ArrayList<int> textureRange;
        textureRange.add(end);
        textureRange.add(texture == nullptr ? 0 : (int)i + 1);
        textureRanges.add(textureRange);
    }
    setTriangles(mesh, ordered);
    mesh->setMaterials(meshMaterials);
    mesh->setOwnsMaterials(true);
    mesh->setTextures(textures);
    mesh->setMaterialRanges(materialRanges);
    mesh->setTextureRanges(textureRanges);
    return PERSISTENCE_OK;
}
