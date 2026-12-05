#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"

// Operations of TriangleMesh which remove or cut triangles.
static const double EPSILON = 1.0e-9;

static const int CUBE_TRIANGLES[12][3] = {
    {0, 2, 1}, {1, 2, 3}, {4, 5, 6}, {5, 7, 6},
    {0, 1, 4}, {1, 5, 4}, {2, 6, 3}, {3, 6, 7},
    {0, 4, 2}, {2, 4, 6}, {1, 3, 5}, {3, 7, 5}
};

static double textureU(const Vector3Dd &p) {
    return p.x() + 2*p.y();
}

static double textureV(const Vector3Dd &p) {
    return p.z() - p.y();
}

static void addRange(java::ArrayList< java::ArrayList<int> > &ranges, int end, int index) {
    java::ArrayList<int> range;
    range.add(end);
    range.add(index);
    ranges.add(range);
}

// Cube of side 2 around the origin, with the normals to the outside. The
// texture coordinates and colors are linear functions of the position.
// Triangles 0 to 3 have the material 0, 4 to 7 the 1 and 8 to 11 the 2.
static void buildCube(TriangleMesh &mesh) {
    java::ArrayList<Vertex> vertexes;
    java::ArrayList<Triangle> triangles;
    java::ArrayList< java::ArrayList<int> > ranges;
    int i;

    for ( i = 0; i < 8; i++ ) {
        Vector3Dd p((i & 1)*2 - 1, ((i >> 1) & 1)*2 - 1, (i >> 2)*2 - 1);
        vertexes.add(Vertex(p, p, textureU(p), textureV(p)));
    }
    for ( i = 0; i < 12; i++ ) {
        triangles.add(Triangle(CUBE_TRIANGLES[i][0], CUBE_TRIANGLES[i][1], CUBE_TRIANGLES[i][2]));
    }
    mesh.setVertexes(vertexes, true, true, true, true);
    mesh.setTriangles(triangles);
    mesh.initVertexColorsArray();
    for ( i = 0; i < 24; i++ ) {
        mesh.getVertexColors().get(i) = (mesh.getVertexPositions().get(i) + 1)/2;
    }
    mesh.calculateNormals();
    addRange(ranges, 4, 0);
    addRange(ranges, 8, 1);
    addRange(ranges, 12, 2);
    mesh.setMaterialRanges(ranges);
}

static Vector3Dd vertexOf(TriangleMesh &mesh, int triangle, int corner) {
    const int i = mesh.getTriangleIndexes().get(3*triangle + corner);
    const java::ArrayList<double> &p = mesh.getVertexPositions();
    return Vector3Dd(p.get(3*i), p.get(3*i + 1), p.get(3*i + 2));
}

static Vector3Dd normalOf(TriangleMesh &mesh, int triangle) {
    const Vector3Dd a = vertexOf(mesh, triangle, 0);
    return vertexOf(mesh, triangle, 1).subtract(a)
        .crossProduct(vertexOf(mesh, triangle, 2).subtract(a));
}

static double areaOf(TriangleMesh &mesh) {
    double area = 0;
    for ( int i = 0; i < mesh.getNumTriangles(); i++ ) {
        area += normalOf(mesh, i).length()/2;
    }
    return area;
}

static void expectAttributesToFollowThePositions(TriangleMesh &mesh) {
    const java::ArrayList<double> &p = mesh.getVertexPositions();
    const int n = mesh.getNumVertices();

    ASSERT_EQ(2*n, (int)mesh.getVertexUvs().size());
    ASSERT_EQ(3*n, (int)mesh.getVertexColors().size());
    for ( int i = 0; i < n; i++ ) {
        const Vector3Dd position(p.get(3*i), p.get(3*i + 1), p.get(3*i + 2));
        EXPECT_NEAR(textureU(position), mesh.getVertexUvs().get(2*i), EPSILON);
        EXPECT_NEAR(textureV(position), mesh.getVertexUvs().get(2*i + 1), EPSILON);
        for ( int k = 0; k < 3; k++ ) {
            EXPECT_NEAR(p.get(3*i + k), 2*mesh.getVertexColors().get(3*i + k) - 1, EPSILON);
        }
    }
}

TEST(TriangleMeshEditionTest, SlicesTheCubeLeavingThePartInside) {
    // Plane, and area of the cube at the side opposite to its normal
    const double cases[][5] = {
        {0, 0, 1, 0, 12}, {0, 0, 1, -0.5, 16}, {0, 2, 0, 1, 8},
        // Faces on the plane: only the one with its normal is removed
        {1, 0, 0, -1, 20}, {1, 0, 0, 1, 4},
        {1, 0, 0, 2, 0}, {1, 0, 0, -2, 24}, {1, 1, 0, 0, 12}
    };
    for ( int i = 0; i < 8; i++ ) {
        // 1. Arrange
        TriangleMesh mesh;
        buildCube(mesh);
        InfinitePlane plane(cases[i][0], cases[i][1], cases[i][2], cases[i][3]);

        // Action
        mesh.slice(plane);

        // Assert
        EXPECT_NEAR(cases[i][4], areaOf(mesh), EPSILON);
    }
}

TEST(TriangleMeshEditionTest, SlicesTheCubeInTwoPartsWhichCompleteIt) {
    const double planes[][4] = {
        {1, 2, 3, 0.3}, {-1, 0.2, 0.1, 0.7}, {0.3, -0.3, 1, -0.1},
        {1, 1, 1, 1}, {1, -1, 1, 0}, {1, 1, 0, 0}
    };
    for ( int i = 0; i < 6; i++ ) {
        // 1. Arrange
        TriangleMesh inside;
        TriangleMesh outside;
        buildCube(inside);
        buildCube(outside);
        InfinitePlane plane(planes[i][0], planes[i][1], planes[i][2], planes[i][3]);
        InfinitePlane opposite(-planes[i][0], -planes[i][1], -planes[i][2], -planes[i][3]);

        // Action
        inside.slice(plane);
        outside.slice(opposite);

        // Assert
        EXPECT_NEAR(24.0, areaOf(inside) + areaOf(outside), EPSILON);
        for ( int j = 0; j < inside.getNumTriangles(); j++ ) {
            const Vector3Dd center = vertexOf(inside, j, 0).add(vertexOf(inside, j, 1))
                .add(vertexOf(inside, j, 2)).multiply(1.0/3.0);
            EXPECT_GT(normalOf(inside, j).dotProduct(center), 0.0);
            for ( int k = 0; k < 3; k++ ) {
                EXPECT_LT(plane.pointDistance(vertexOf(inside, j, k)), EPSILON);
            }
        }
        expectAttributesToFollowThePositions(inside);
        expectAttributesToFollowThePositions(outside);
        EXPECT_EQ(3*inside.getNumVertices(), (int)inside.getVertexNormals().size());
        EXPECT_EQ(0, (int)inside.getVertexTangents().size());
        EXPECT_EQ(0, (int)inside.getVertexBinormals().size());
    }
}

TEST(TriangleMeshEditionTest, KeepsTheMaterialOfEachTriangleWhenSliced) {
    // 1. Arrange
    TriangleMesh mesh;
    buildCube(mesh);
    InfinitePlane plane(1, 2, 3, 0.3);

    // Action
    mesh.slice(plane);

    // Assert
    ASSERT_EQ(3, (int)mesh.getMaterialRanges().size());
    ASSERT_EQ(mesh.getNumTriangles(), mesh.getMaterialRanges().get(2).get(0));
    int range = 0;
    for ( int i = 0; i < mesh.getNumTriangles(); i++ ) {
        while ( i >= mesh.getMaterialRanges().get(range).get(0) ) {
            range++;
        }
        // Materials 0, 1 and 2 are for the faces along z, y and x
        const Vector3Dd n = normalOf(mesh, i).normalized();
        const int material = mesh.getMaterialRanges().get(range).get(1);
        const double along = material == 0 ? n.z() : material == 1 ? n.y() : n.x();
        EXPECT_NEAR(1.0, along*along, EPSILON);
    }
}

TEST(TriangleMeshEditionTest, CompactsKeepingTheAttributesOfTheOthers) {
    // 1. Arrange
    TriangleMesh mesh;
    buildCube(mesh);
    mesh.getVertexSelections().get(7) = true;
    const java::ArrayList<double> normals = mesh.getVertexNormals();
    const java::ArrayList<double> triangleNormals = mesh.getTriangleNormals();
    int i;
    int k;
    // Only the triangles without the vertex 0 are left, and one is wrong
    for ( i = 0; i < 12; i++ ) {
        for ( k = 0; k < 3; k++ ) {
            if ( CUBE_TRIANGLES[i][k] == 0 || (i == 1 && k == 1) ) {
                mesh.getTriangleIndexes().get(3*i + k) = i == 0 ? -1 : 100;
            }
        }
    }

    // Action
    mesh.compact();

    // Assert
    ASSERT_EQ(7, mesh.getNumVertices());
    ASSERT_EQ(8, mesh.getNumTriangles());
    expectAttributesToFollowThePositions(mesh);
    ASSERT_EQ(21, (int)mesh.getVertexNormals().size());
    for ( i = 0; i < 21; i++ ) {
        EXPECT_EQ(normals.get(i + 3), mesh.getVertexNormals().get(i));
    }
    for ( i = 0; i < 6; i++ ) {
        EXPECT_EQ(triangleNormals.get(i + 6), mesh.getTriangleNormals().get(i));
    }
    EXPECT_FALSE(mesh.getVertexSelections().get(0));
    EXPECT_TRUE(mesh.getVertexSelections().get(6));
    EXPECT_EQ(2, mesh.getMaterialRanges().get(0).get(0));
    EXPECT_EQ(5, mesh.getMaterialRanges().get(1).get(0));
    EXPECT_EQ(8, mesh.getMaterialRanges().get(2).get(0));
}

TEST(TriangleMeshEditionTest, RemovesTheTrianglesOfTheSelectedVertices) {
    // 1. Arrange
    TriangleMesh mesh;
    buildCube(mesh);
    mesh.getVertexSelections().get(7) = true;

    // Action
    mesh.removeSelectedVertices();

    // Assert
    EXPECT_EQ(7, mesh.getNumVertices());
    EXPECT_EQ(9, mesh.getNumTriangles());
    EXPECT_EQ(21, (int)mesh.getVertexNormals().size());
    expectAttributesToFollowThePositions(mesh);
}
