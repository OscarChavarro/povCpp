#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"

/*
C++ counterpart of Java's `Md2ViewerElementPathTest`: the element paths of
the MD2 viewer (`doc/assetViewerContract.md`), on a model of two triangles
and two OpenGL commands (a strip and a fan), whose third command is the
count of zero that ends them.
*/
namespace {

java::ArrayList<int> row(int a, int b, int c)
{
    java::ArrayList<int> values;
    values.add(a);
    values.add(b);
    values.add(c);
    return values;
}

void initMesh(Md2Mesh& mesh)
{
    mesh.numTriangles = 2;
    mesh.triangles.add(row(0, 1, 2));
    mesh.triangles.add(row(0, 1, 2));
    mesh.triangles.add(row(2, 1, 3));
    mesh.triangles.add(row(2, 1, 3));
    mesh.glCmdIsStrip.add(true);
    mesh.glCmdIsStrip.add(false);
}

const char* kindName(Md2ViewerSelectionKind kind)
{
    return kind == Md2ViewerSelectionKind::TRIANGLE ? "TRIANGLE" : "GL_COMMAND";
}

/// The kind, index and corner of the selection of a path, or "null"
std::string parse(const char* elementName)
{
    Md2Mesh mesh;
    initMesh(mesh);
    Md2ViewerSelection* selection = Md2ViewerElementPath::parse(elementName, "type", &mesh);
    if ( selection == nullptr ) {
        return "null";
    }
    std::string text = std::string(kindName(selection->getKind())) + " " +
                       std::to_string(selection->getIndex()) + " " + std::to_string(selection->getCorner());
    delete selection;
    return text;
}

std::vector<std::string> parseAll(const std::vector<const char*>& elementNames)
{
    std::vector<std::string> selections;
    for ( const char* elementName : elementNames ) {
        selections.push_back(parse(elementName));
    }
    return selections;
}

}

TEST(Md2ViewerElementPathTest, given_theRootPath_when_parsed_then_itIsTheWholeModel)
{
    // 1. Arrange
    const char* elementName = Md2ViewerElementPath::ROOT;

    // Action
    bool root = Md2ViewerElementPath::isRoot(elementName);
    std::string selection = parse(elementName);

    // Assert
    EXPECT_TRUE(root);
    EXPECT_FALSE(Md2ViewerElementPath::isRoot("md2.triangles[0]"));
    EXPECT_EQ("null", selection);
}

TEST(Md2ViewerElementPathTest, given_trianglePaths_when_parsed_then_theyNameTheTriangle)
{
    // 1. Arrange
    Md2Mesh mesh;
    initMesh(mesh);

    // Action
    Md2ViewerSelection* selection = Md2ViewerElementPath::parse("md2.triangles.triangle[1]", "int[][]", &mesh);

    // Assert
    ASSERT_NE(nullptr, selection);
    EXPECT_EQ(Md2ViewerSelectionKind::TRIANGLE, selection->getKind());
    EXPECT_EQ(1, selection->getIndex());
    EXPECT_EQ(-1, selection->getCorner());
    EXPECT_STREQ("md2.triangles.triangle[1]", selection->getElementName().c_str());
    EXPECT_STREQ("int[][]", selection->getType().c_str());
    EXPECT_EQ("TRIANGLE 1 -1", parse("md2.triangles[1]"));
    EXPECT_EQ("TRIANGLE 0 -1", parse("md2.triangles.triangle[0].vertexIndices"));
    delete selection;
}

TEST(Md2ViewerElementPathTest, given_cornerPaths_when_parsed_then_theCornerIsEmphasized)
{
    // 1. Arrange
    std::vector<const char*> elementNames = {
        "md2.triangles.triangle[1].vertexIndices.indices[2]",
        "md2.triangles.triangle[1].texCoordIndices.indices[0]",
        "md2.triangles[1].vertexIndices[1]",
        "md2.triangles[1].vertexIndices.indices[3]",
        "md2.triangles[1].otherIndices.indices[2]"
    };

    // Action
    std::vector<std::string> selections = parseAll(elementNames);

    // Assert
    EXPECT_EQ(std::vector<std::string>({"TRIANGLE 1 2", "TRIANGLE 1 0", "TRIANGLE 1 1", "TRIANGLE 1 -1",
                                        "TRIANGLE 1 -1"}),
              selections);
}

TEST(Md2ViewerElementPathTest, given_glCommandPaths_when_parsed_then_theyNameTheCommand)
{
    // 1. Arrange
    std::vector<const char*> elementNames = {
        "md2.glCommands.glCommand[1]",
        "md2.glCommands[0]",
        "md2.glCommands.glCommand[1].vertices.vertex[0]"
    };

    // Action
    std::vector<std::string> selections = parseAll(elementNames);

    // Assert
    EXPECT_EQ(std::vector<std::string>({"GL_COMMAND 1 -1", "GL_COMMAND 0 -1", "GL_COMMAND 1 -1"}), selections);
}

TEST(Md2ViewerElementPathTest, given_indicesOutOfRange_when_parsed_then_nothingIsSelected)
{
    // 1. Arrange
    std::vector<const char*> elementNames = {
        "md2.triangles.triangle[2]",
        "md2.triangles[99999999999]",
        "md2.glCommands.glCommand[2]",
        "md2.glCommands[3]"
    };

    // Action
    std::vector<std::string> selections = parseAll(elementNames);

    // Assert
    EXPECT_EQ(std::vector<std::string>(elementNames.size(), "null"), selections);
}

TEST(Md2ViewerElementPathTest, given_otherPaths_when_parsed_then_nothingIsSelected)
{
    // 1. Arrange
    std::vector<const char*> elementNames = {
        "",
        "md2.",
        "md2.triangles",
        "md2.triangles.triangle",
        "md2.triangles.vertex[0]",
        "md2..triangles[0]",
        "md2.triangles[0].",
        "md2.frames.frame[0]",
        "quake.triangles[0]",
        "md2.triangles[-1]",
        "md2.triangles[a]"
    };

    // Action
    std::vector<std::string> selections = parseAll(elementNames);

    // Assert
    EXPECT_EQ(std::vector<std::string>(elementNames.size(), "null"), selections);
}

TEST(Md2ViewerElementPathTest, given_aModelWithoutTriangles_when_aTriangleIsParsed_then_nothingIsSelected)
{
    // 1. Arrange
    Md2Mesh mesh;
    initMesh(mesh);
    // C++ port note: Java sets the triangles to null
    mesh.triangles.clear();

    // Action
    Md2ViewerSelection* selection = Md2ViewerElementPath::parse("md2.triangles[0]", "int[][]", &mesh);

    // Assert
    EXPECT_EQ(nullptr, selection);
    delete selection;
}
