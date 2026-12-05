#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/processing/BezierPatchTessellator.h"
#include "vsdk/toolkit/processing/TessellationMeshCheck.h"

// The patch mesh samples the Bezier surface and faces its u x v side.
TEST(BezierPatchTessellatorTest, VerticesLieOnTheBezierSurface) {
    // 1. Arrange
    Vector3Dd net[4][4];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            net[i][j] = Vector3Dd(i, j, (i == 1 || i == 2) && (j == 1 || j == 2) ? 0.6 : 0.2*i);
        }
    }
    SubdividedBezierPatch patch(BezierPatchSubdivision::UniformGrid, 4, 4, 0.0, net);
    // The vertex normals are S_u x S_v, here +z at the center of the flat-sided net.
    const Vector3Dd center = BezierPatchTessellator::surfaceNormal(patch, 0.5, 0.5);

    // Action
    TriangleMesh* mesh = BezierPatchTessellator::tessellate(patch, 6, 9);

    // Assert
    ASSERT_NE(nullptr, mesh);
    EXPECT_EQ(7*10, mesh->getNumVertices());
    EXPECT_EQ(2*6*9, mesh->getNumTriangles());

    // Action / Assert
    const java::ArrayList<double>& uvs = mesh->getVertexUvs();
    const java::ArrayList<double>& faceNormals = mesh->getTriangleNormals();
    const java::ArrayList<int>& indices = mesh->getTriangleIndexes();
    for (int v = 0; v < mesh->getNumVertices(); v++) {
        const Vector3Dd expected = patch.evaluate(uvs.get(v*2), uvs.get(v*2 + 1));
        EXPECT_LT(TessellationMeshCheck::vertex(*mesh, v).subtract(expected).length(), 1e-12);
    }
    for (int t = 0; t < mesh->getNumTriangles(); t++) {
        double u = 0, v = 0;
        for (int k = 0; k < 3; k++) {
            u += uvs.get(indices.get(t*3 + k)*2)/3.0;
            v += uvs.get(indices.get(t*3 + k)*2 + 1)/3.0;
        }
        const Vector3Dd n(faceNormals.get(t*3), faceNormals.get(t*3 + 1), faceNormals.get(t*3 + 2));
        EXPECT_GT(n.dotProduct(BezierPatchTessellator::surfaceNormal(patch, u, v)), 0.9) << t;
    }

    // Assert
    EXPECT_GT(center.z(), 0.9);
    delete mesh;

    // Action
    TriangleMesh* tessellated1 = BezierPatchTessellator::tessellate(patch, 0, 3);
    TriangleMesh* tessellated2 =
        BezierPatchTessellator::tessellate(patch, 3, BezierPatchTessellator::MAXIMUM_STEPS + 1);

    // Assert
    EXPECT_EQ(nullptr, tessellated1);
    EXPECT_EQ(nullptr, tessellated2);
}
