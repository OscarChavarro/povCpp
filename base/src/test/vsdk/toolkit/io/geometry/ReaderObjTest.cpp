#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <unistd.h>
#include <gtest/gtest.h>
#include "java/io/File.h"
#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/ReaderObj.h"

namespace {

const std::string GEOMETRY = VITRAL_REPOSITORY_ROOT "/etc/geometry/";

/** A folder of its own for the files of each test. */
class ReaderObjTest : public ::testing::Test {
  protected:
    std::string folder;
    std::vector<std::string> files;
    SimpleScene scene;

    void SetUp() override
    {
        std::string pattern = ::testing::TempDir() + "readerObj_XXXXXX";
        std::vector<char> path(pattern.begin(), pattern.end());
        path.push_back('\0');
        ASSERT_NE(mkdtemp(path.data()), nullptr);
        folder = std::string(path.data()) + "/";
    }

    void TearDown() override
    {
        for ( const std::string& file : files ) {
            std::remove(file.c_str());
        }
        rmdir(folder.c_str());
    }

    /** Writes the text as a file of the folder. */
    std::string writeText(const std::string& name, const std::string& text)
    {
        std::string path = folder + name;
        std::ofstream out(path.c_str(), std::ios::binary);
        out << text;
        files.push_back(path);
        return path;
    }

    /** Writes the lines as a file of the folder. */
    std::string write(const std::string& name, std::initializer_list<const char*> lines)
    {
        std::string text;
        for ( const char* line : lines ) {
            text += std::string(line) + "\n";
        }
        return writeText(name, text);
    }

    SimpleBody* read(const std::string& path)
    {
        scene.getSimpleBodies().clear();
        ReaderObj::importEnvironment(java::File(path.c_str()), &scene);
        EXPECT_EQ(scene.getSimpleBodies().size(), 1);
        return scene.getSimpleBodies().get(0);
    }

    java::ArrayList<TriangleMesh>& meshes(const std::string& path)
    {
        return ((TriangleMeshGroup*)read(path)->getGeometry())->getMeshes();
    }
};

/** The corner of a triangle as the file has it: (x, -z, y) is (x, y, z). */
std::vector<double> position(TriangleMesh& mesh, int triangle, int corner)
{
    int vertex = mesh.getTriangleIndexes().get(3 * triangle + corner);
    java::ArrayList<double>& p = mesh.getVertexPositions();
    return {p.get(3 * vertex), p.get(3 * vertex + 2), -p.get(3 * vertex + 1)};
}

std::vector<double> uv(TriangleMesh& mesh, int triangle, int corner)
{
    int vertex = mesh.getTriangleIndexes().get(3 * triangle + corner);
    return {mesh.getVertexUvs().get(2 * vertex), mesh.getVertexUvs().get(2 * vertex + 1)};
}

std::vector<double> normal(TriangleMesh& mesh, int triangle, int corner)
{
    int vertex = mesh.getTriangleIndexes().get(3 * triangle + corner);
    java::ArrayList<double>& n = mesh.getVertexNormals();
    return {n.get(3 * vertex), n.get(3 * vertex + 2), -n.get(3 * vertex + 1)};
}

bool same(const ColorRgb& color, double r, double g, double b)
{
    return color.r() == r && color.g() == g && color.b() == b;
}

void expectNear(const std::vector<double>& actual, const std::vector<double>& expected)
{
    ASSERT_EQ(actual.size(), expected.size());
    for ( size_t i = 0; i < actual.size(); i++ ) {
        EXPECT_NEAR(actual[i], expected[i], 1e-12) << i;
    }
}

std::vector<std::vector<int>> ranges(java::ArrayList< java::ArrayList<int> >& table)
{
    std::vector<std::vector<int>> out;
    for ( long int i = 0; i < table.size(); i++ ) {
        out.push_back({table.get(i).get(0), table.get(i).get(1)});
    }
    return out;
}

std::vector<std::string> names(TriangleMesh& mesh)
{
    std::vector<std::string> out;
    for ( long int i = 0; i < mesh.getMaterials().size(); i++ ) {
        out.push_back(mesh.getMaterials().get(i)->getName().c_str());
    }
    return out;
}

std::vector<std::string> meshNames(java::ArrayList<TriangleMesh>& meshes)
{
    std::vector<std::string> out;
    for ( long int i = 0; i < meshes.size(); i++ ) {
        out.push_back(meshes.get(i).getName().c_str());
    }
    return out;
}

TEST_F(ReaderObjTest, given_sampleFile_when_reading_then_hasAMeshForEachGroup)
{
    // 1. Arrange
    std::string file = GEOMETRY + "trivial.obj";

    // Action
    SimpleBody* body = read(file);

    // Assert
    EXPECT_TRUE(same(body->getMaterial()->getDiffuse(), 0.5, 0.9, 0.5));
    java::ArrayList<TriangleMesh>& list = ((TriangleMeshGroup*)body->getGeometry())->getMeshes();
    EXPECT_EQ(meshNames(list), (std::vector<std::string>{"group1", "group2"}));
    TriangleMesh& first = list.get(0);
    EXPECT_EQ(first.getNumTriangles(), 3);
    EXPECT_EQ(names(first), (std::vector<std::string>{"testRed", "testGreen", "testBlue"}));
    EXPECT_EQ(ranges(first.getMaterialRanges()),
              (std::vector<std::vector<int>>{{0, 0}, {1, 0}, {2, 1}, {3, 2}}));
    EXPECT_EQ(list.get(1).getNumTriangles(), 5);
    // Which textures are read depends on the image formats of the port
    std::vector<std::vector<int>> textureRanges = ranges(list.get(1).getTextureRanges());
    ASSERT_EQ(textureRanges.size(), 4u);
    for ( size_t i = 0; i < textureRanges.size(); i++ ) {
        EXPECT_EQ(textureRanges[i][0], 0);
    }
}

TEST_F(ReaderObjTest, given_eachFormOfCorner_when_reading_then_findsItsIndexes)
{
    // 1. Arrange
    std::string file = write("corners.obj",
        {"v 0 0 0", "v 1 0 0", "v 1 1 0", "v\t0 1 0", "vt 0.25 0.5 w", "vt 0.75 1 9",
         "vn 0 0 1", "vn 0 1 0", "f 1 2 3", "f -4 -2 -1", "f 1/1 2/2 3/1",
         "f 1//2 3//1 4//2", "f 2/2/1 3/1/2 4/x/1", "f 1/1/1 2/2/1", "f 9 1 2"});

    // Action
    TriangleMesh& mesh = meshes(file).get(0);

    // Assert
    EXPECT_EQ(mesh.getNumTriangles(), 6);
    expectNear(position(mesh, 1, 2), {0, 1, 0});
    EXPECT_EQ(uv(mesh, 0, 0), (std::vector<double>{0, 0}));
    expectNear(normal(mesh, 0, 0), {0, 0, 0});
    EXPECT_EQ(uv(mesh, 2, 1), (std::vector<double>{0.75, 1}));
    expectNear(normal(mesh, 2, 1), {0, 0, 0});
    EXPECT_EQ(uv(mesh, 3, 1), (std::vector<double>{0, 0}));
    expectNear(normal(mesh, 3, 0), {0, 1, 0});
    EXPECT_EQ(uv(mesh, 4, 0), (std::vector<double>{0.75, 1}));
    expectNear(normal(mesh, 4, 0), {0, 0, 1});
    EXPECT_EQ(uv(mesh, 4, 2), (std::vector<double>{0, 0}));
    expectNear(position(mesh, 5, 0), {0, 0, 0});
}

TEST_F(ReaderObjTest, given_repeatedCorners_when_reading_then_sharesTheirVertexes)
{
    // 1. Arrange
    std::string file = write("square.obj", {"v 0 0 0", "v 1 0 0", "v 1 1 0", "v 0 1 0",
                                            "vn 0 0 1", "f 1//1 2//1 3//1 4//1", "f 1 2 3"});

    // Action
    TriangleMesh& mesh = meshes(file).get(0);

    // Assert
    EXPECT_EQ(mesh.getNumTriangles(), 3);
    EXPECT_EQ(mesh.getNumVertices(), 7);
    std::vector<int> indexes;
    for ( long int i = 0; i < mesh.getTriangleIndexes().size(); i++ ) {
        indexes.push_back(mesh.getTriangleIndexes().get(i));
    }
    EXPECT_EQ(indexes, (std::vector<int>{0, 1, 2, 0, 2, 3, 4, 5, 6}));
}

TEST_F(ReaderObjTest, given_objects_when_reading_then_sharesThePositionsAndSkipsEmptyOnes)
{
    // 1. Arrange
    std::string file = write("objects.obj",
        {"# objects", "g named", "o first", "v 0 0 0", "v 1 0 0", "v 0 1 0", "f 1 2 3", "g",
         "s 1", "o empty", "o last", "v 0 0 1", "f 1 2 4"});

    // Action
    java::ArrayList<TriangleMesh>& list = meshes(file);

    // Assert
    EXPECT_EQ(meshNames(list), (std::vector<std::string>{"first", "last"}));
    expectNear(position(list.get(1), 0, 2), {0, 0, 1});
    EXPECT_EQ(names(list.get(0)), (std::vector<std::string>{"default obj material"}));
    EXPECT_EQ(ranges(list.get(0).getMaterialRanges()), (std::vector<std::vector<int>>{{0, 0}}));
}

TEST_F(ReaderObjTest, given_fileWithoutPositions_when_reading_then_hasNoMeshes)
{
    // 1. Arrange
    std::string file = write("empty.obj", {"g nothing", "usemtl none"});

    // Action
    java::ArrayList<TriangleMesh>& list = meshes(file);

    // Assert
    EXPECT_EQ(list.size(), 0);
}

TEST_F(ReaderObjTest, given_materialLibrary_when_reading_then_usesItsMaterials)
{
    // 1. Arrange
    write("lib.mtl", {"Kd 0.1 0.2 0.3", "newmtl red", "Kd 1 0 0", "Ka 0.1 0.1 0.1",
                      "Ks 0.5 0.5 0.5", "Ns 20", "d 0.5", "newmtl blue", "Ke 0.2 0.2 0.2",
                      "Tf 0.3 0.3 0.3", "Ni 1.5", "Tr 0.25", "illum 2", "map_Kd none.png",
                      "newmtl teal", "Kt 0 0.5 0.5"});
    std::string file = write("material.obj",
        {"mtllib lib.mtl", "v 0 0 0", "v 1 0 0", "v 0 1 0", "usemtl red", "f 1 2 3",
         "usemtl missing", "f 1 2 3", "usemtl blue", "f 1 2 3", "usemtl teal", "g second",
         "f 3 2 1"});

    // Action
    java::ArrayList<TriangleMesh>& list = meshes(file);

    // Assert
    java::ArrayList<SimpleMaterial*>& materials = list.get(0).getMaterials();
    EXPECT_EQ(names(list.get(0)),
              (std::vector<std::string>{"red", "VSDK_default_material", "blue", "teal"}));
    SimpleMaterial* red = materials.get(0);
    EXPECT_TRUE(same(red->getDiffuse(), 1, 0, 0));
    EXPECT_NEAR(red->getAmbient().r(), 0.1, 1e-7);
    EXPECT_TRUE(same(red->getSpecular(), 0.5, 0.5, 0.5));
    EXPECT_EQ(red->getPhongExponent(), 20.0);
    EXPECT_EQ(red->getOpacity(), 0.5);
    EXPECT_FALSE(red->isDoubleSided());
    SimpleMaterial* blue = materials.get(2);
    EXPECT_NEAR(blue->getEmission().r(), 0.2, 1e-7);
    EXPECT_NEAR(blue->getTransmittance().g(), 0.3, 1e-7);
    EXPECT_EQ(blue->getIndexOfRefraction(), 1.5);
    EXPECT_EQ(blue->getOpacity(), 0.75);
    EXPECT_EQ(materials.get(3)->getTransmittance().b(), 0.5);
    EXPECT_EQ(ranges(list.get(0).getMaterialRanges()),
              (std::vector<std::vector<int>>{{0, 0}, {1, 0}, {2, 1}, {3, 2}, {3, 3}}));
    SimpleMaterial* first = list.get(1).getMaterials().get(0);
    EXPECT_EQ(std::string(first->getName().c_str()), "default");
    EXPECT_NEAR(first->getDiffuse().b(), 0.3, 1e-7);
}

TEST_F(ReaderObjTest, given_missingLibrary_when_reading_then_usesDefaultMaterials)
{
    // 1. Arrange
    std::string file = write("nolib.obj", {"mtllib absent.mtl", "usemtl red", "v 0 0 0",
                                           "v 1 0 0", "v 0 1 0", "f 1 2 3"});

    // Action
    TriangleMesh& mesh = meshes(file).get(0);

    // Assert
    EXPECT_EQ(names(mesh), (std::vector<std::string>{"VSDK_default_material"}));
}

TEST_F(ReaderObjTest, given_libraryWithoutDefaultLines_when_readingWithoutUsemtl_then_usesItsFirstNamedMaterial)
{
    // 1. Arrange
    write("named.mtl", {"# only named materials", "newmtl gray", "Kd 0.8 0.8 0.8", "newmtl red",
                         "Kd 1 0 0"});
    std::string file = write("nousemtl.obj", {"mtllib named.mtl", "v 0 0 0", "v 1 0 0",
                                              "v 0 1 0", "f 1 2 3"});

    // Action
    TriangleMesh& mesh = meshes(file).get(0);

    // Assert
    EXPECT_EQ(names(mesh), (std::vector<std::string>{"gray"}));
    EXPECT_NEAR(mesh.getMaterials().get(0)->getDiffuse().r(), 0.8, 1e-7);
}

TEST_F(ReaderObjTest, given_textures_when_reading_then_readsEachFileOnce)
{
    // 1. Arrange
    std::ifstream earth(VITRAL_REPOSITORY_ROOT "/etc/textures/miniearth.png", std::ios::binary);
    writeText("earth.png", std::string(std::istreambuf_iterator<char>(earth),
                                       std::istreambuf_iterator<char>()));
    std::string file = write("textures.obj",
        {"v 0 0 0", "v 1 0 0", "v 0 1 0", "usemap earth.png", "f 1 2 3", "usemap (null)",
         "f 1 2 3", "usemap absent.png", "usemap earth.png", "f 1 2 3", "usemap absent.png"});

    // Action
    TriangleMesh& mesh = meshes(file).get(0);

    // Assert
    ASSERT_EQ(mesh.getTextures().size(), 1);
    EXPECT_NE(mesh.getTextures().get(0), nullptr);
    EXPECT_EQ(ranges(mesh.getTextureRanges()),
              (std::vector<std::vector<int>>{{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 1}, {0, 1}}));
}

TEST_F(ReaderObjTest, given_brokenFiles_when_reading_then_throws)
{
    // 1. Arrange
    const char* lines[] = {"v 1 2", "vn 1 x 2", "vt 1", "usemtl", "mtllib", "usemap"};
    write("broken.mtl", {"newmtl red", "Kd 1 0"});
    std::string brokenLibrary = write("library.obj", {"mtllib broken.mtl"});
    write("number.mtl", {"Ns x"});
    std::string brokenNumber = write("number.obj", {"mtllib number.mtl"});
    std::vector<std::pair<std::string, std::string>> cases;
    for ( const char* line : lines ) {
        cases.push_back({write(std::string("broken_") + std::to_string(cases.size()) + ".obj",
                               {line}),
                         std::string("\"") + line + "\" is malformed"});
    }
    cases.push_back({brokenLibrary, "\"Kd 1 0\" is malformed"});
    cases.push_back({brokenNumber, "\"Ns x\" is malformed"});
    cases.push_back({GEOMETRY + "absent.obj", ""});

    for ( const auto& broken : cases ) {
        // Action / Assert
        try {
            read(broken.first);
            ADD_FAILURE() << broken.first << " was read";
        }
        catch ( const java::IOException& e ) {
            EXPECT_NE(std::string(e.getMessage().c_str()).find(broken.second), std::string::npos)
                << e.getMessage().c_str();
        }
    }
}

}
