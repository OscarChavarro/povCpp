#include <cstdio>
#include <string>
#include <unistd.h>
#include <gtest/gtest.h>
#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/io/geometry/EnvironmentPersistenceTest.java`.
The C++ port reads only OBJ and PLY scenes: it has no ASE nor VRML readers,
so the tests of those formats are not ported, and their files are left
unread as the ones of an unknown extension.
*/
namespace {

const char* const VRML_TRIANGLE =
    "#VRML V2.0 utf8\n"
    "Shape { geometry IndexedFaceSet {\n"
    "  coord Coordinate { point [ 0 0 0, 1 0 0, 0 1 0 ] }\n"
    "  coordIndex [ 0 1 2 -1 ]\n"
    "} }\n";

} // namespace

TEST(EnvironmentPersistenceTest, given_plyFile_when_importing_then_readsItsMesh)
{
    // 1. Arrange
    java::File file(VITRAL_REPOSITORY_ROOT "/etc/geometry/mug.ply");
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(file, &scene);

    // Assert
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    TriangleMesh* mesh = dynamic_cast<TriangleMesh*>(
        scene.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(mesh, nullptr);
    EXPECT_EQ(mesh->getNumTriangles(), 3450);
}

TEST(EnvironmentPersistenceTest, given_fileOfAnUnknownExtension_when_importing_then_leavesTheSceneEmpty)
{
    // 1. Arrange
    std::string path = ::testing::TempDir() + "environment_" +
        std::to_string(::getpid()) + "_triangle.txt";
    FILE* out = std::fopen(path.c_str(), "w");
    ASSERT_NE(out, nullptr);
    std::fputs(VRML_TRIANGLE, out);
    std::fclose(out);
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(java::File(path.c_str()), &scene);
    std::remove(path.c_str());

    // Assert
    EXPECT_EQ(scene.getSimpleBodies().size(), 0);
}
