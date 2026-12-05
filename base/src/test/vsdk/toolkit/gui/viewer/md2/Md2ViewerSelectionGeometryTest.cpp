#include <initializer_list>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"

/*
C++ counterpart of Java's `Md2ViewerSelectionGeometryTest`: what the MD2
viewer draws for a selection, on a model of five vertices in a plane z = 0
and one animation of two key frames, where the model moves 2 units along x.
It is shown halfway between them (t = 0.5), where it has moved 1 unit. Its
vertex normals point to +z. Its OpenGL commands are a strip of four
vertices, then a fan of three, wound clockwise seen from +z.
*/
namespace {

const float EPS = 1.0e-6f;

template <class T>
java::ArrayList<T> listOf(std::initializer_list<T> values)
{
    java::ArrayList<T> list;
    for ( T value : values ) {
        list.add(value);
    }
    return list;
}

void initMesh(Md2Mesh& mesh)
{
    mesh.frameNames.add(java::String("run1"));
    mesh.frameNames.add(java::String("run2"));
    mesh.frameVertices.add(listOf<float>({0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1, 0, 2, 0, 0}));
    mesh.frameVertices.add(listOf<float>({2, 0, 0, 3, 0, 0, 2, 1, 0, 3, 1, 0, 4, 0, 0}));
    mesh.frameNormalIndices.add(listOf<short>({0, 0, 0, 0, 0}));
    mesh.frameNormalIndices.add(listOf<short>({1, 1, 1, 1, 1}));
    mesh.numTriangles = 1;
    mesh.triangles.add(listOf<int>({0, 1, 2}));
    mesh.triangles.add(listOf<int>({5, 6, 7}));
    mesh.glCmdIsStrip.add(true);
    mesh.glCmdVertIndexStrip.add(listOf<int>({0, 1, 2, 3}));
    mesh.glCmdTexCoordsStrip.add(listOf<float>({0, 0, 0, 0, 0, 0, 0, 0}));
    mesh.glCmdIsStrip.add(false);
    mesh.glCmdVertIndexFan.add(listOf<int>({1, 3, 4}));
    mesh.glCmdTexCoordsFan.add(listOf<float>({0, 0, 0, 0, 0, 0}));
    mesh.setFrameTimeSeg(0.25f);
    mesh.setElapsedTimeSeg(0.125f);
}

Md2ViewerSelection command(int index)
{
    return Md2ViewerSelection(Md2ViewerSelectionKind::GL_COMMAND, index, -1,
                              java::String("md2.glCommands[") + java::String::valueOf(index) + "]",
                              "Md2GlCommand");
}

void expectVector(const Vector3Dd& actual, double x, double y, double z)
{
    EXPECT_NEAR(x, actual.x(), EPS);
    EXPECT_NEAR(y, actual.y(), EPS);
    EXPECT_NEAR(z, actual.z(), EPS);
}

void expectFloats(const std::vector<float>& expected, const java::ArrayList<float>& actual, long from = 0)
{
    ASSERT_LE(from + (long)expected.size(), actual.size());
    for ( size_t i = 0; i < expected.size(); i++ ) {
        EXPECT_NEAR(expected[i], actual.get(from + (long)i), EPS) << i;
    }
}

std::vector<std::string> texts(const java::ArrayList<Md2ViewerCornerLabel>& corners)
{
    std::vector<std::string> list;
    for ( long i = 0; i < corners.size(); i++ ) {
        list.push_back(corners.get(i).getText().c_str());
    }
    return list;
}

}

TEST(Md2ViewerSelectionGeometryTest, given_aStrip_when_built_then_itsTrianglesAlternateTheirWinding)
{
    // 1. Arrange
    Md2Mesh mesh;
    initMesh(mesh);

    // Action
    Md2ViewerSelectionGeometry* geometry = Md2ViewerSelectionGeometry::build(&mesh, command(0));

    // Assert
    ASSERT_NE(nullptr, geometry);
    EXPECT_EQ(18, geometry->getTriangles().size());
    expectFloats({1, 0, 0, 2, 0, 0, 1, 1, 0, 1, 1, 0, 2, 0, 0, 2, 1, 0}, geometry->getTriangles());
    EXPECT_EQ(2 * 18, geometry->getEdges().size());
    expectFloats({1, 0, 0, 2, 0, 0}, geometry->getEdges());
    expectVector(geometry->getCenter(), 1.5, 0.5, 0);
    ASSERT_NE(nullptr, geometry->getNormal());
    expectVector(*geometry->getNormal(), 0, 0, 1);
    EXPECT_STREQ("glCommand 0 \xC2\xB7 triangle strip of 4 vertices", geometry->getDescription().c_str());
    EXPECT_EQ(std::vector<std::string>({"0: v 0", "1: v 1", "2: v 2", "3: v 3"}), texts(geometry->getCorners()));
    delete geometry;
}

TEST(Md2ViewerSelectionGeometryTest, given_aFanWoundClockwise_when_built_then_itFacesItsVertexNormals)
{
    // 1. Arrange
    Md2Mesh mesh;
    initMesh(mesh);

    // Action
    Md2ViewerSelectionGeometry::CommandList list = Md2ViewerSelectionGeometry::commandList(&mesh, 1);
    Md2ViewerSelectionGeometry* geometry = Md2ViewerSelectionGeometry::build(&mesh, command(1));

    // Assert
    EXPECT_FALSE(list.isStrip());
    EXPECT_EQ(0, list.getIndex());
    ASSERT_NE(nullptr, geometry);
    EXPECT_EQ(9, geometry->getTriangles().size());
    expectFloats({2, 0, 0, 2, 1, 0, 3, 0, 0}, geometry->getTriangles());
    expectVector(geometry->getCenter(), 7.0 / 3.0, 1.0 / 3.0, 0);
    ASSERT_NE(nullptr, geometry->getNormal());
    expectVector(*geometry->getNormal(), 0, 0, 1);
    EXPECT_STREQ("glCommand 1 \xC2\xB7 triangle fan of 3 vertices", geometry->getDescription().c_str());
    delete geometry;
}

TEST(Md2ViewerSelectionGeometryTest, given_aTriangleWithACorner_when_built_then_itsLabelsNameItsIndices)
{
    // 1. Arrange
    Md2Mesh mesh;
    initMesh(mesh);
    Md2ViewerSelection selection(Md2ViewerSelectionKind::TRIANGLE, 0, 1,
                                 "md2.triangles[0].vertexIndices.indices[1]", "uint16");

    // Action
    Md2ViewerSelectionGeometry* geometry = Md2ViewerSelectionGeometry::build(&mesh, selection);

    // Assert
    ASSERT_NE(nullptr, geometry);
    const java::ArrayList<Md2ViewerCornerLabel>& corners = geometry->getCorners();
    EXPECT_EQ(9, geometry->getTriangles().size());
    EXPECT_STREQ("triangle 0 \xC2\xB7 vertices 0, 1, 2 \xC2\xB7 texture coordinates 5, 6, 7",
                 geometry->getDescription().c_str());
    EXPECT_EQ(std::vector<std::string>({"v 0 \xC2\xB7 t 5", "v 1 \xC2\xB7 t 6", "v 2 \xC2\xB7 t 7"}),
              texts(corners));
    ASSERT_EQ(3, corners.size());
    EXPECT_FALSE(corners.get(0).isEmphasized());
    EXPECT_TRUE(corners.get(1).isEmphasized());
    EXPECT_FALSE(corners.get(2).isEmphasized());
    expectVector(corners.get(1).getPosition(), 2, 0, 0);
    expectVector(geometry->getCenter(), 4.0 / 3.0, 1.0 / 3.0, 0);
    delete geometry;
}

TEST(Md2ViewerSelectionGeometryTest, given_aModelWithoutFrames_when_built_then_thereIsNoGeometry)
{
    // 1. Arrange
    Md2Mesh mesh;
    mesh.glCmdIsStrip.add(true);
    mesh.glCmdVertIndexStrip.add(listOf<int>({0, 1, 2}));

    // Action
    Md2ViewerSelectionGeometry* geometry = Md2ViewerSelectionGeometry::build(&mesh, command(0));

    // Assert
    EXPECT_EQ(nullptr, geometry);
}
