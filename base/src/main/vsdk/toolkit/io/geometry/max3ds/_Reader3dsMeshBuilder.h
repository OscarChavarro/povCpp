#ifndef ___READER_3DS_MESH_BUILDER__
#define ___READER_3DS_MESH_BUILDER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialMapping.h"

class TriangleMesh;
class _Reader3dsChunk;
class _Reader3dsMaterialLibrary;

/**
Builds the triangle mesh of a `_Reader3dsChunk::ID_TRIANGLE_MESH` chunk: its
vertices, texture coordinates, triangles and the materials of its triangles.

C++ port of Java's `vsdk.toolkit.io.geometry._Reader3dsMeshBuilder`. C++
port notes: `read` answers a `PersistenceStatus`, or
`_Reader3dsChunk::FORMAT_ERROR` with its problem when a material mapping
names a triangle the mesh does not have (Java throws an `IOException`). The
mesh owns its materials (`TriangleMesh::setOwnsMaterials`); its textures
belong to the scene.
*/
class _Reader3dsMeshBuilder {
public:
    /**
    Reads the mesh of the chunk into `outMesh`.
    @param outProblem why the mesh is not consistent, for `FORMAT_ERROR`
    */
    static int read(const _Reader3dsChunk& meshChunk,
                    _Reader3dsMaterialLibrary* materials, TriangleMesh* outMesh,
                    java::String* outProblem);

private:
    java::ArrayList<double> positions;
    java::ArrayList<double> uvs;
    java::ArrayList<int> triangles;
    java::ArrayList<_Reader3dsMaterialMapping> mappings;

    _Reader3dsMeshBuilder();

    static int readVertices(const _Reader3dsChunk& chunk,
                            java::ArrayList<double>* outPositions);
    static int readTexCoords(const _Reader3dsChunk& chunk,
                             java::ArrayList<double>* outUvs);
    int readTriangleList(const _Reader3dsChunk& chunk);
    int readFaces(const _Reader3dsChunk& chunk);
    int build(_Reader3dsMaterialLibrary* materials, TriangleMesh* mesh,
              java::String* outProblem);
    int mappedTriangles() const;
    static void setTriangles(TriangleMesh* mesh,
                             const java::ArrayList<int>& indexes);
    int setTrianglesByMaterial(TriangleMesh* mesh,
                               _Reader3dsMaterialLibrary* materials,
                               java::String* outProblem);
};

#endif
