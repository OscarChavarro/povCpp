#include <cstdio>
#include <sstream>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/File.h"
#include "java/io/FileOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "vsdk/toolkit/io/geometry/obj/WriterObj.h"

namespace {

/**
A triangle at the height z: (0, 0, z), (1, 0, z) and (0, 1, z), with the
texture coordinates (0, 0), (1, 0) and (0, 1) and the normal (0, 0, 1) when
asked for.
*/
TriangleMesh* triangle(double z, bool withUvs, bool withNormals)
{
    TriangleMesh* mesh = new TriangleMesh();
    mesh->initVertexPositionsArray(3);
    java::ArrayList<double>& positions = mesh->getVertexPositions();
    positions.set(3, 1);
    positions.set(7, 1);
    positions.set(2, z);
    positions.set(5, z);
    positions.set(8, z);
    if ( withUvs ) {
        mesh->initVertexUvsArray();
        mesh->getVertexUvs().set(2, 1);
        mesh->getVertexUvs().set(5, 1);
    }
    if ( withNormals ) {
        mesh->initVertexNormalsArray();
        java::ArrayList<double>& normals = mesh->getVertexNormals();
        normals.set(2, 1);
        normals.set(5, 1);
        normals.set(8, 1);
    }
    mesh->initTriangleArrays(1);
    mesh->getTriangleIndexes().set(1, 1);
    mesh->getTriangleIndexes().set(2, 2);
    return mesh;
}

/** A scene that owns a body for each geometry. */
void addBodies(SimpleScene& scene, std::initializer_list<Geometry*> geometries)
{
    for ( Geometry* geometry : geometries ) {
        SimpleBody* body = new SimpleBody();
        body->setGeometry(geometry);
        scene.getSimpleBodies().add(body);
    }
}

std::string write(SimpleScene& scene)
{
    java::ByteArrayOutputStream out;
    WriterObj::exportEnvironment(out, &scene);
    return std::string((const char*)out.toByteArray(), out.size());
}

/** The position of a corner of the triangles of the mesh. */
std::vector<double> cornerPosition(TriangleMesh& mesh, int corner)
{
    int vertex = mesh.getTriangleIndexes().get(corner);
    java::ArrayList<double>& positions = mesh.getVertexPositions();
    return {positions.get(3 * vertex), positions.get(3 * vertex + 1),
            positions.get(3 * vertex + 2)};
}

std::vector<std::string> faces(const std::string& text)
{
    std::vector<std::string> result;
    std::istringstream in(text);
    std::string line;
    while ( std::getline(in, line) ) {
        if ( line.compare(0, 2, "f ") == 0 ) {
            result.push_back(line);
        }
    }
    return result;
}

TEST(WriterObjTest, given_meshWithUvsAndNormals_when_writing_then_writesItYUp)
{
    // 1. Arrange
    SimpleScene scene;
    addBodies(scene, {triangle(2, true, true)});

    // Action
    std::string text = write(scene);

    // Assert
    EXPECT_EQ(text,
        "# OBJ File generated with VitralSDK.\n"
        "# http://sophia.javeriana.edu.co/~ochavarr\n"
        "# 3 vertex positions\n"
        "v 0.0 2.0 0.0\n"
        "v 1.0 2.0 0.0\n"
        "v 0.0 2.0 -1.0\n"
        "# 3 vertex texture coordinates\n"
        "vt 0.0 0.0\n"
        "vt 1.0 0.0\n"
        "vt 0.0 1.0\n"
        "# 3 vertex normals\n"
        "vn 0.0 1.0 0.0\n"
        "vn 0.0 1.0 0.0\n"
        "vn 0.0 1.0 0.0\n"
        "# 1 triangles\n"
        "o NewObject\n"
        "f 1/1/1 2/2/2 3/3/3\n");
}

TEST(WriterObjTest,
     given_threeMeshes_when_writing_then_numbersTheVerticesOfEachAfterTheOthers)
{
    // 1. Arrange
    SimpleScene scene;
    addBodies(scene, {triangle(0, false, false), triangle(1, false, false),
                      triangle(2, false, false)});

    // Action
    std::string text = write(scene);

    // Assert
    EXPECT_EQ(faces(text),
              (std::vector<std::string>{"f 1 2 3", "f 4 5 6", "f 7 8 9"}));
}

TEST(WriterObjTest,
     given_meshesWithOnlyUvsOrOnlyNormals_when_writing_then_cornersReferToWhatTheyHave)
{
    // 1. Arrange
    SimpleScene scene;
    addBodies(scene, {triangle(0, true, false), triangle(1, false, true)});

    // Action
    std::string text = write(scene);

    // Assert
    EXPECT_EQ(faces(text), (std::vector<std::string>{"f 1/1 2/2 3/3",
                                                     "f 4//4 5//5 6//6"}));
}

TEST(WriterObjTest,
     given_sceneOfSeveralGeometries_when_readingTheFileBack_then_hasItsMeshes)
{
    // 1. Arrange
    TriangleMesh* mesh = triangle(2, true, true);
    FunctionalExplicitSurface* surface = new FunctionalExplicitSurface("x*y");
    SimpleScene scene;
    addBodies(scene, {mesh, new Sphere(1), surface});
    std::string path = ::testing::TempDir() + "writerObj_" +
        std::to_string(::getpid()) + ".obj";
    {
        java::FileOutputStream out(path.c_str());
        EnvironmentPersistence::exportEnvironmentObj(out, &scene);
        out.close();
    }
    SimpleScene back;

    // Action
    EnvironmentPersistence::importEnvironment(java::File(path.c_str()), &back);
    std::remove(path.c_str());

    // Assert
    ASSERT_EQ(back.getSimpleBodies().size(), 1);
    java::ArrayList<TriangleMesh>& meshes =
        ((TriangleMeshGroup*)back.getSimpleBodies().get(0)->getGeometry())
            ->getMeshes();
    TriangleMesh* originals[] = {mesh, surface->getInternalTriangleMesh()};
    ASSERT_EQ(meshes.size(), 2);
    for ( int i = 0; i < 2; i++ ) {
        ASSERT_EQ(meshes.get(i).getNumTriangles(),
                  originals[i]->getNumTriangles());
        for ( int corner = 0; corner < 3 * originals[i]->getNumTriangles();
              corner++ ) {
            std::vector<double> expected =
                cornerPosition(*originals[i], corner);
            std::vector<double> read = cornerPosition(meshes.get(i), corner);
            for ( int k = 0; k < 3; k++ ) {
                EXPECT_NEAR(read[k], expected[k], 1e-12)
                    << "mesh " << i << ", corner " << corner;
            }
        }
    }
}

}
