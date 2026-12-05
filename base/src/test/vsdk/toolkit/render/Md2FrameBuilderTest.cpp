#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/render/Md2FrameBuilder.h"

/*
C++ counterpart of Java's `Md2FrameBuilderTest`.
*/
namespace {

const double EPS = 1.0e-6;

java::ArrayList<float> floats(const float* values, int n)
{
    java::ArrayList<float> out;

    for ( int i = 0; i < n; i++ ) {
        out.add(values[i]);
    }
    return out;
}

java::ArrayList<short> shorts(short a, short b, short c)
{
    java::ArrayList<short> out;

    out.add(a);
    out.add(b);
    out.add(c);
    return out;
}

java::ArrayList<int> ints(const int* values, int n)
{
    java::ArrayList<int> out;

    for ( int i = 0; i < n; i++ ) {
        out.add(values[i]);
    }
    return out;
}

void initMesh(Md2Mesh& mesh)
{
    const float frame0[] = {0, 0, 0, 1, 0, 0, 0, 1, 0};
    const float frame1[] = {2, 0, 0, 3, 0, 0, 2, 1, 0};
    const int triangle[] = {0, 1, 2};
    const float texCoords[] = {0, 0, 1, 0, 0, 0.25f};

    mesh.frameNames.add(java::String("run1"));
    mesh.frameNames.add(java::String("run2"));
    mesh.frameVertices.add(floats(frame0, 9));
    mesh.frameVertices.add(floats(frame1, 9));
    mesh.frameNormalIndices.add(shorts(0, 0, 0));
    mesh.frameNormalIndices.add(shorts(2, 2, 2));
    mesh.numTriangles = 1;
    mesh.triangles.add(ints(triangle, 3));
    mesh.triangles.add(ints(triangle, 3));
    mesh.texCoords = floats(texCoords, 6);
    mesh.setFrameTimeSeg(0.25f);
}

}

TEST(Md2FrameBuilderTest, given_halfwayBetweenFrames_when_built_then_positionsAndNormalsAreInterpolated)
{
    // 1. Arrange
    Md2Mesh mesh;

    initMesh(mesh);
    mesh.setElapsedTimeSeg(0.125f);

    // Action
    Md2FrameBuilder::Frame* frame = Md2FrameBuilder::buildFrame(&mesh);

    // Assert
    ASSERT_NE(frame, nullptr);
    EXPECT_EQ(frame->getVertexCount(), 3);
    EXPECT_NEAR(frame->getPositions().get(0), 1.0f, EPS);
    EXPECT_NEAR(frame->getPositions().get(3), 2.0f, EPS);
    float expected = (Md2Mesh::anorms[0][2] + Md2Mesh::anorms[2][2]) / 2;
    EXPECT_NEAR(frame->getNormals().get(2), expected, EPS);
    // The texture coordinate v is flipped
    EXPECT_NEAR(frame->getUvs().get(5), 0.75f, EPS);
    delete frame;
}

TEST(Md2FrameBuilderTest, given_lastFrameOfTheAnimation_when_framesSelected_then_itLoopsToTheFirst)
{
    // 1. Arrange
    Md2Mesh mesh;
    float selection[3];

    initMesh(mesh);
    mesh.setElapsedTimeSeg(0.25f * 1.5f);

    // Action
    Md2FrameBuilder::selectFrames(&mesh, selection);

    // Assert
    EXPECT_EQ(selection[0], 1.0f);
    EXPECT_EQ(selection[1], 0.0f);
    EXPECT_NEAR(selection[2], 0.5f, EPS);
}

TEST(Md2FrameBuilderTest, given_stripsAndFans_when_built_then_theyAreTurnedToTriangles)
{
    // 1. Arrange
    Md2Mesh mesh;
    const int strip[] = {0, 1, 2, 0};
    const float stripUv[] = {0, 0, 1, 0, 0, 1, 0, 0};
    const int fan[] = {2, 0, 1};
    const float fanUv[] = {0, 1, 0, 0, 1, 0};

    initMesh(mesh);
    mesh.glCmdVertIndexStrip.add(ints(strip, 4));
    mesh.glCmdTexCoordsStrip.add(floats(stripUv, 8));
    mesh.glCmdVertIndexFan.add(ints(fan, 3));
    mesh.glCmdTexCoordsFan.add(floats(fanUv, 6));

    // Action
    Md2FrameBuilder::Frame* frame = Md2FrameBuilder::buildFrame(&mesh);

    // Assert
    ASSERT_NE(frame, nullptr);
    // A strip of 4 vertices makes 2 triangles, a fan of 3 makes 1
    EXPECT_EQ(frame->getVertexCount(), 9);
    // The second triangle of the strip is turned around: 2, 1, 0
    EXPECT_NEAR(frame->getPositions().get(3 * 3 + 1), 1.0f, EPS);
    EXPECT_NEAR(frame->getPositions().get(4 * 3), 1.0f, EPS);
    // The fan starts at its center, vertex 2
    EXPECT_NEAR(frame->getPositions().get(6 * 3 + 1), 1.0f, EPS);
    delete frame;
}

TEST(Md2FrameBuilderTest, given_meshWithoutFrames_when_built_then_isNull)
{
    // 1. Arrange
    Md2Mesh mesh;

    // Action
    Md2FrameBuilder::Frame* frame = Md2FrameBuilder::buildFrame(&mesh);

    // Assert
    EXPECT_EQ(frame, nullptr);
}
