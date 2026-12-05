#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/PolyhedralBoundedSolidShading.h"

/*
C++ counterpart of Java's `PolyhedralBoundedSolidShadingTest`. C++ port
note: `java::HashMap` can not be iterated, so the normals of the smoothed
vertex normals map are read at the keys of the eight corners of the cube.
*/
namespace {

const double EPS = 1.0e-6;

PolyhedralBoundedSolid* createCube()
{
    Box box(Vector3Dd(1, 1, 1));
    return box.exportToPolyhedralBoundedSolid();
}

/** Gray material lit only by its ambient and diffuse terms */
SimpleMaterial createMaterial()
{
    return SimpleMaterial()
        .withAmbient(ColorRgb(0.1, 0.1, 0.1))
        .withDiffuse(ColorRgb(0.5, 0.5, 0.5))
        .withSpecular(ColorRgb(0, 0, 0));
}

}

TEST(PolyhedralBoundedSolidShadingTest, given_coordinates_when_keyed_then_quantizedToMillionths)
{
    // 1. Arrange
    double x = 0.5;

    // Action
    java::String key = PolyhedralBoundedSolidShading::vertexKey(x, -0.25,
        1e-7);

    // Assert
    EXPECT_TRUE(key.equals("500000,-250000,0"));
}

TEST(PolyhedralBoundedSolidShadingTest, given_cube_when_facesChecked_then_allAreShadedWithUnitNormals)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();

    // Action
    int shaded = 0;
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        if ( PolyhedralBoundedSolidShading::isShadedFace(
                 solid->getPolygonsList().get(i)) ) {
            shaded++;
            EXPECT_NEAR(PolyhedralBoundedSolidShading::calculateFaceNormal(
                solid->getPolygonsList().get(i)).length(), 1, EPS);
        }
    }

    // Assert
    EXPECT_EQ(shaded, 6);
    EXPECT_FALSE(PolyhedralBoundedSolidShading::isShadedFace(nullptr));
    delete solid;
}

TEST(PolyhedralBoundedSolidShadingTest, given_cube_when_smoothedNormalsBuilt_then_threeFacesPerCorner)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();

    // Action
    PolyhedralBoundedSolidShading::VertexNormals normals =
        PolyhedralBoundedSolidShading::buildSmoothedVertexNormals(solid);

    // Assert
    EXPECT_EQ(normals.size(), 8);
    for ( int i = 0; i < 8; i++ ) {
        const java::ArrayList<Vector3Dd>* n = normals.get(
            PolyhedralBoundedSolidShading::vertexKey((i & 1) ? 0.5 : -0.5,
                (i & 2) ? 0.5 : -0.5, (i & 4) ? 0.5 : -0.5));
        ASSERT_NE(n, nullptr);
        EXPECT_EQ(n->size(), 3);
    }
    delete solid;
}

TEST(PolyhedralBoundedSolidShadingTest, given_cornerNormals_when_resolvedWithThresholds_then_averagesOnlyCloseFaces)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createCube();
    PolyhedralBoundedSolidShading::VertexNormals normals =
        PolyhedralBoundedSolidShading::buildSmoothedVertexNormals(solid);
    Vector3Dd up(0, 0, 1);

    // Action
    Vector3Dd sharp = PolyhedralBoundedSolidShading::resolveVertexNormal(
        &normals, 0.5, 0.5, 0.5, up, 45);
    Vector3Dd smooth = PolyhedralBoundedSolidShading::resolveVertexNormal(
        &normals, 0.5, 0.5, 0.5, up, 100);
    Vector3Dd flat = PolyhedralBoundedSolidShading::resolveVertexNormal(
        nullptr, 0.5, 0.5, 0.5, up, 100);

    // Assert
    EXPECT_NEAR(sharp.z(), 1, EPS);
    double c = 1 / std::sqrt(3.0);
    EXPECT_NEAR(smooth.x(), c, EPS);
    EXPECT_NEAR(smooth.y(), c, EPS);
    EXPECT_NEAR(smooth.z(), c, EPS);
    // C++ port note: Java checks it is the same object, here an equal value
    EXPECT_EQ(flat.x(), up.x());
    EXPECT_EQ(flat.y(), up.y());
    EXPECT_EQ(flat.z(), up.z());
    delete solid;
}

TEST(PolyhedralBoundedSolidShadingTest, given_pointFacingTheLight_when_flatColorEvaluated_then_ambientPlusDiffuse)
{
    // 1. Arrange
    SimpleMaterial material = createMaterial();
    Vector3Dd camera(0, 0, 5);
    PointLight light(Vector3Dd(0, 0, 10), ColorRgb(1, 1, 1));
    java::ArrayList<Light*> lights;
    lights.add(&light);

    // Action
    ColorRgb front = PolyhedralBoundedSolidShading::evaluateFlatColor(
        Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1), material, &lights, &camera);
    ColorRgb back = PolyhedralBoundedSolidShading::evaluateFlatColor(
        Vector3Dd(0, 0, 0), Vector3Dd(0, 0, -1), material, &lights, &camera);

    // Assert
    EXPECT_NEAR(front.r(), 0.6, EPS);
    EXPECT_NEAR(back.g(), 0.6, EPS);
}

TEST(PolyhedralBoundedSolidShadingTest, given_triangle_when_flatShaded_then_oneColorForItsThreeVertices)
{
    // 1. Arrange
    const float positionValues[] = { 0, 0, 0, 1,   1, 0, 0, 1,   0, 1, 0, 1 };
    const float normalValues[] = { 0, 0, 1,   0, 0, 1,   0, 0, 1 };
    java::ArrayList<float> positions;
    java::ArrayList<float> normals;
    for ( float v : positionValues ) {
        positions.add(v);
    }
    for ( float v : normalValues ) {
        normals.add(v);
    }
    Matrix4x4d identity = Matrix4x4d::identityMatrix();
    PointLight light(Vector3Dd(0, 0, 10), ColorRgb(1, 1, 1));
    java::ArrayList<Light*> lights;
    lights.add(&light);
    Vector3Dd camera(0, 0, 5);

    // Action
    PolyhedralBoundedSolidShading::FlatShadedTriangles triangles =
        PolyhedralBoundedSolidShading::buildFlatShadedTriangles(positions,
            normals, identity, identity, createMaterial(), &lights, &camera);

    // Assert
    const float expected[] = { 0, 0, 0,   1, 0, 0,   0, 1, 0 };
    ASSERT_EQ(triangles.getPositions().size(), 9);
    for ( int i = 0; i < 9; i++ ) {
        EXPECT_FLOAT_EQ(triangles.getPositions().get(i), expected[i]);
    }
    ASSERT_EQ(triangles.getColors().size(), 9);
    for ( long i = 0; i < triangles.getColors().size(); i++ ) {
        EXPECT_NEAR((double)triangles.getColors().get(i), 0.6, 1e-3);
    }
}
