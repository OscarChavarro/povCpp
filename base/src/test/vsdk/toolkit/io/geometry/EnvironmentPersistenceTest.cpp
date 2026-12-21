#include <cstdio>
#include <string>
#include <unistd.h>
#include <gtest/gtest.h>
#include "java/io/File.h"
#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/io/geometry/EnvironmentPersistenceTest.java`.
The C++ port reads OBJ, PLY, 3DS and VRML scenes (VRML also compressed with
gzip, when built with zlib), but no ASE: its tests are not ported, and its
files are left unread as the ones of an unknown extension.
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

TEST(EnvironmentPersistenceTest, given_vrmlFiles_when_importing_then_readsThemWhateverTheCaseOfTheExtension)
{
    const char* const names[] = { "triangle.wrl", "triangle.WRL" };
    for ( int i = 0; i < 2; i++ ) {
        // 1. Arrange
        std::string path = ::testing::TempDir() + "environment_" +
            std::to_string(::getpid()) + "_" + names[i];
        FILE* out = std::fopen(path.c_str(), "w");
        ASSERT_NE(out, nullptr);
        std::fputs(VRML_TRIANGLE, out);
        std::fclose(out);
        SimpleScene scene;

        // Action
        EnvironmentPersistence::importEnvironment(java::File(path.c_str()), &scene);
        std::remove(path.c_str());

        // Assert
        ASSERT_EQ(scene.getSimpleBodies().size(), 1) << names[i];
        TriangleMesh* mesh = dynamic_cast<TriangleMesh*>(
            scene.getSimpleBodies().get(0)->getGeometry());
        ASSERT_NE(mesh, nullptr) << names[i];
        EXPECT_EQ(mesh->getNumTriangles(), 1) << names[i];
    }
}

TEST(EnvironmentPersistenceTest, given_vrmlFileWithAnImageTexture_when_importing_then_readsTheImageBesideIt)
{
    // 1. Arrange: etc/geometry/vrml/earth.wrl names ../../textures/miniearth.png
    java::File file(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl");
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(file, &scene);

    // Assert
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    EXPECT_NE(dynamic_cast<Sphere*>(scene.getSimpleBodies().get(0)->getGeometry()), nullptr);
#ifdef VITRAL_WITH_PNG
    Image* texture = scene.getSimpleBodies().get(0)->getTexture();
    ASSERT_NE(texture, nullptr);
    EXPECT_GT(texture->getXSize(), 0);
    EXPECT_GT(texture->getYSize(), 0);
#endif
}

#ifdef VITRAL_WITH_JPEG
TEST(EnvironmentPersistenceTest, given_vrmlFileWithAPanorama_when_importing_then_makesACubemapOfTheJpegImages)
{
    // 1. Arrange: etc/geometry/vrml/lightsAndBackground.wrl names the six faces of ../../cubemaps/dorise1
    java::File file(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/lightsAndBackground.wrl");
    SimpleScene scene;

    // Action
    EnvironmentPersistence::importEnvironment(file, &scene);

    // Assert
    CubemapBackground* cubemap = dynamic_cast<CubemapBackground*>(scene.getActiveBackground());
    ASSERT_NE(cubemap, nullptr);
    for ( int i = 0; i < 6; i++ ) {
        ASSERT_NE(cubemap->getImages()[i], nullptr);
        EXPECT_GT(cubemap->getImages()[i]->getXSize(), 0);
    }
}
#endif

TEST(EnvironmentPersistenceTest, given_vrmlFileWithAnError_when_importing_then_throwsWithItsLineAndLeavesTheSceneAsItWas)
{
    // 1. Arrange: a scene with one body; errors/unknownNode.wrl has an error on line 3
    SimpleScene scene;
    EnvironmentPersistence::importEnvironment(java::File(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earthPixel.wrl"), &scene);
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    java::ArrayList<java::String> messages;
    java::String problem;

    // Action
    try {
        EnvironmentPersistence::importEnvironment(
            java::File(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/errors/unknownNode.wrl"), &scene, &messages);
    }
    catch ( const java::IOException& e ) {
        problem = e.getMessage();
    }

    // Assert
    EXPECT_GE(problem.indexOf("line 3: error: unknown node type Teapot"), 0) << problem.c_str();
    EXPECT_EQ(scene.getSimpleBodies().size(), 1);
}

TEST(EnvironmentPersistenceTest, given_vrmlFileWithWarnings_when_importingWithMessages_then_givesThemWithTheirLines)
{
    // 1. Arrange: grouping.wrl inlines doesNotExist.wrl on line 80
    SimpleScene scene;
    java::ArrayList<java::String> messages;

    // Action
    EnvironmentPersistence::importEnvironment(
        java::File(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/grouping.wrl"), &scene, &messages);

    // Assert
    ASSERT_GT(messages.size(), 0);
    bool missingInline = false;
    for ( long i = 0; i < messages.size(); i++ ) {
        EXPECT_TRUE(messages.get(i).startsWith("grouping.wrl: line ")) << messages.get(i).c_str();
        missingInline = missingInline || messages.get(i).indexOf("line 80: warning:") >= 0;
    }
    EXPECT_TRUE(missingInline);
    EXPECT_GT(scene.getSimpleBodies().size(), 0);
}

#ifdef VITRAL_WITH_ZLIB
TEST(EnvironmentPersistenceTest, given_gzipCompressedVrmlFile_when_importing_then_readsTheSameSceneAsThePlainOne)
{
    // 1. Arrange
    SimpleScene plain;
    SimpleScene compressed;
    java::ArrayList<java::String> plainMessages;
    java::ArrayList<java::String> compressedMessages;

    // Action
    EnvironmentPersistence::importEnvironment(
        java::File(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl"), &plain, &plainMessages);
    EnvironmentPersistence::importEnvironment(
        java::File(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl.gz"), &compressed, &compressedMessages);

    // Assert
    ASSERT_EQ(compressed.getSimpleBodies().size(), 1);
    Sphere* sphere = dynamic_cast<Sphere*>(compressed.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(sphere, nullptr);
    EXPECT_EQ(sphere->getRadius(), 6.371);
    EXPECT_EQ(compressed.getCameras().size(), plain.getCameras().size());
    EXPECT_EQ(compressed.getLights().size(), plain.getLights().size());
    EXPECT_EQ(compressedMessages.size(), plainMessages.size());
#ifdef VITRAL_WITH_PNG
    EXPECT_NE(compressed.getSimpleBodies().get(0)->getTexture(), nullptr);
#endif
}

TEST(EnvironmentPersistenceTest, given_truncatedGzipVrmlFile_when_importing_then_throwsAndLeavesTheSceneAsItWas)
{
    // 1. Arrange: the first half of earth.wrl.gz
    std::string bytes;
    FILE* in = std::fopen(VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml/earth.wrl.gz", "rb");
    ASSERT_NE(in, nullptr);
    int c;
    while ( (c = std::fgetc(in)) != EOF ) {
        bytes.push_back(static_cast<char>(c));
    }
    std::fclose(in);
    std::string path = ::testing::TempDir() + "environment_" +
        std::to_string(::getpid()) + "_truncated.wrl.gz";
    FILE* out = std::fopen(path.c_str(), "wb");
    ASSERT_NE(out, nullptr);
    std::fwrite(bytes.data(), 1, bytes.size() / 2, out);
    std::fclose(out);
    SimpleScene scene;
    java::String problem;

    // Action
    try {
        EnvironmentPersistence::importEnvironment(java::File(path.c_str()), &scene, nullptr);
    }
    catch ( const java::IOException& e ) {
        problem = e.getMessage();
    }
    std::remove(path.c_str());

    // Assert
    EXPECT_GE(problem.indexOf("gzip"), 0) << problem.c_str();
    EXPECT_EQ(scene.getSimpleBodies().size(), 0);
}
#endif
