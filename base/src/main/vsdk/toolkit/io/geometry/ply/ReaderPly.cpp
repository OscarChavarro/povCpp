#include "java/io/FileInputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/Callable.h"
#include "java/util/concurrent/ExecutorService.h"
#include "java/util/concurrent/Executors.h"
#include "java/util/concurrent/Future.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/ply/ReaderPly.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyHeader.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyRecords.h"

struct ReaderPlyTriangleIndices {
    int point0;
    int point1;
    int point2;

    // Only used by ArrayList
    ReaderPlyTriangleIndices() : point0(0), point1(0), point2(0)
    {
    }

    ReaderPlyTriangleIndices(int inA, int inB, int inC) : point0(inA), point1(inB), point2(inC)
    {
    }
};

/** The fan of triangles of a polygon: (0, i - 1, i) for each i. */
static void addFaceTriangles(
    const java::ArrayList<int>& indices,
    java::ArrayList<ReaderPlyTriangleIndices>* triangles)
{
    if ( triangles == 0 || indices.size() < 3 ) {
        return;
    }

    for ( long int i = 2; i < indices.size(); i++ ) {
        triangles->add(ReaderPlyTriangleIndices(indices.get(0), indices.get(i - 1), indices.get(i)));
    }
}

/** The x, y and z of a vertex record; 0 for those it has not. */
static Vector3Dd readVertex(const _ReaderPlyElement& element, _ReaderPlyRecords& records)
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    for ( long int i = 0; i < element.properties.size(); i++ ) {
        const _ReaderPlyProperty& property = element.properties.get(i);
        if ( !records.hasMore() ) {
            break;
        }
        if ( property.list ) {
            records.skipList(property);
            continue;
        }
        double value = records.readDouble(property.type);
        if ( property.name.equals("x") ) {
            x = value;
        }
        else if ( property.name.equals("y") ) {
            y = value;
        }
        else if ( property.name.equals("z") ) {
            z = value;
        }
    }
    return Vector3Dd(x, y, z);
}

/** Adds the triangles of the vertex index lists of a face record. */
static void readFace(
    const _ReaderPlyElement& element,
    _ReaderPlyRecords& records,
    java::ArrayList<ReaderPlyTriangleIndices>* triangles)
{
    for ( long int i = 0; i < element.properties.size(); i++ ) {
        const _ReaderPlyProperty& property = element.properties.get(i);
        if ( !records.hasMore() ) {
            break;
        }
        if ( property.isFaceIndexList() ) {
            int count = records.readInt(property.countType);
            java::ArrayList<int> indices;
            for ( int j = 0; j < count && records.hasMore(); j++ ) {
                indices.add(records.readInt(property.type));
            }
            addFaceTriangles(indices, triangles);
        }
        else if ( property.list ) {
            records.skipList(property);
        }
        else {
            records.skip(property.type);
        }
    }
}

static SimpleMaterial* makeDefaultPlyMaterial()
{
    SimpleMaterial* material = new SimpleMaterial();
    *material = material->withAmbient(ColorRgb(0.18, 0.18, 0.18));
    *material = material->withDiffuse(ColorRgb(0.72, 0.76, 0.70));
    *material = material->withSpecular(ColorRgb(0.2, 0.2, 0.2));
    *material = material->withDoubleSided(false);
    return material;
}

class ReaderPlyVertexBuildTask : public java::Callable< java::ArrayList<Vertex>* > {
private:
    const java::ArrayList<Vector3Dd>* vertices;

public:
    explicit ReaderPlyVertexBuildTask(const java::ArrayList<Vector3Dd>* inVertices)
        : vertices(inVertices)
    {
    }

    virtual java::ArrayList<Vertex>* call()
    {
        java::ArrayList<Vertex>* out = new java::ArrayList<Vertex>();
        if ( vertices == 0 ) {
            return out;
        }
        out->ensureCapacity(vertices->size());
        for ( long int i = 0; i < vertices->size(); i++ ) {
            Vertex vertex((*vertices).get(i));
            out->add(vertex);
        }
        return out;
    }
};

class ReaderPlyTriangleBuildTask : public java::Callable< java::ArrayList<Triangle>* > {
private:
    const java::ArrayList<ReaderPlyTriangleIndices>* triangles;
    int vertexCount;

public:
    ReaderPlyTriangleBuildTask(
        const java::ArrayList<ReaderPlyTriangleIndices>* inTriangles,
        int inVertexCount)
        : triangles(inTriangles), vertexCount(inVertexCount)
    {
    }

    virtual java::ArrayList<Triangle>* call()
    {
        java::ArrayList<Triangle>* out = new java::ArrayList<Triangle>();
        if ( triangles == 0 ) {
            return out;
        }
        out->ensureCapacity(triangles->size());
        for ( long int i = 0; i < triangles->size(); i++ ) {
            const ReaderPlyTriangleIndices& t = (*triangles).get(i);
            if ( t.point0 >= 0 && t.point0 < vertexCount &&
                 t.point1 >= 0 && t.point1 < vertexCount &&
                 t.point2 >= 0 && t.point2 < vertexCount ) {
                out->add(Triangle(t.point0, t.point1, t.point2));
            }
        }
        return out;
    }
};

static TriangleMesh* buildTriangleMesh(
    const java::ArrayList<Vector3Dd>& vertices,
    const java::ArrayList<ReaderPlyTriangleIndices>& triangles)
{
    if ( vertices.size() <= 0 || triangles.size() <= 0 ) {
        return 0;
    }

    java::ExecutorService* executorService = java::Executors::newFixedThreadPool(2);
    java::Future< java::ArrayList<Vertex>* > vertexFuture =
        executorService->submit(new ReaderPlyVertexBuildTask(&vertices));
    java::Future< java::ArrayList<Triangle>* > triangleFuture =
        executorService->submit(new ReaderPlyTriangleBuildTask(&triangles, (int)vertices.size()));

    java::ArrayList<Vertex>* meshVertices = vertexFuture.get();
    java::ArrayList<Triangle>* meshTriangles = triangleFuture.get();
    executorService->shutdownNow();
    delete executorService;

    if ( meshTriangles->size() == 0 ) {
        delete meshVertices;
        delete meshTriangles;
        return 0;
    }

    TriangleMesh* mesh = new TriangleMesh();
    mesh->setName("PLY mesh");
    mesh->setVertexes(*meshVertices, false, false, false, false);
    mesh->setTriangles(*meshTriangles);
    mesh->calculateNormals();

    java::ArrayList<SimpleMaterial*> materials;
    materials.add(makeDefaultPlyMaterial());
    mesh->setMaterials(materials);
    mesh->setOwnsMaterials(true);
    java::ArrayList< java::ArrayList<int> > materialRanges;
    java::ArrayList<int> materialRange;
    materialRange.add(0);
    materialRange.add(0);
    materialRanges.add(materialRange);
    mesh->setMaterialRanges(materialRanges);

    delete meshVertices;
    delete meshTriangles;
    return mesh;
}

static void rotateLikeObj(java::ArrayList<Vector3Dd>& vertices)
{
    const double pi = 3.14159265358979323846;
    Matrix4x4d rotation;
    rotation = rotation.axisRotation(90.0 * pi / 180.0, Vector3Dd(1, 0, 0));

    for ( long int i = 0; i < vertices.size(); i++ ) {
        vertices.get(i) = rotation.multiply(vertices.get(i));
    }
}

ReaderPlyResult* ReaderPly::importGeometry(const java::File& sceneFile)
{
    java::FileInputStream inputStream(sceneFile.getPath().c_str());
    ReaderPlyResult* result = importGeometry(inputStream);
    inputStream.close();
    return result;
}

ReaderPlyResult* ReaderPly::importGeometry(java::InputStream& inputStream)
{
    _ReaderPlyHeader header = _ReaderPlyHeader::read(inputStream);
    _ReaderPlyRecords* records = _ReaderPlyRecords::of(header, inputStream);
    java::ArrayList<Vector3Dd> vertices;
    java::ArrayList<ReaderPlyTriangleIndices> triangles;

    try {
        for ( long int i = 0; i < header.elements.size(); i++ ) {
            const _ReaderPlyElement& element = header.elements.get(i);
            if ( element.name.equals("vertex") ) {
                vertices.ensureCapacity(element.count);
            }
            for ( int j = 0; j < element.count; j++ ) {
                records->begin();
                if ( element.name.equals("vertex") ) {
                    vertices.add(readVertex(element, *records));
                }
                else if ( element.name.equals("face") ) {
                    readFace(element, *records, &triangles);
                }
                else {
                    records->skipRest(element);
                }
            }
        }
    }
    catch ( ... ) {
        delete records;
        throw;
    }
    delete records;

    rotateLikeObj(vertices);

    ReaderPlyResult* result = new ReaderPlyResult();
    result->pointCloud = vertices;
    result->triangleMesh = buildTriangleMesh(vertices, triangles);
    return result;
}

static void addMeshToScene(TriangleMesh* mesh, java::ArrayList<SimpleBody*>& bodies)
{
    if ( mesh == 0 ) {
        return;
    }
    SimpleBody* body = new SimpleBody();
    body->setGeometry(mesh);
    body->setPosition(Vector3Dd());
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(makeDefaultPlyMaterial());
    bodies.add(body);
}

void ReaderPly::importEnvironment(const java::File& sceneFile, SimpleScene* scene)
{
    if ( scene == 0 ) {
        return;
    }

    ReaderPlyResult* result = importGeometry(sceneFile);
    TriangleMesh* mesh = result->detachTriangleMesh();
    delete result;
    if ( mesh == 0 ) {
        Logger::reportMessage("ReaderPly", Logger::WARNING, "importEnvironment",
                              "PLY file contains no triangle mesh");
        return;
    }
    addMeshToScene(mesh, scene->getSimpleBodies());
}
