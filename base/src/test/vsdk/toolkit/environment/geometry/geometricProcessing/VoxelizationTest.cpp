#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/Voxelization.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"

// Voxelization of a mesh in volumes with equal and different sizes.
static const double HEIGHT = 0.1;
static const double SLOPE = 0.8;

// Quadrilateral z = HEIGHT + SLOPE*x, for x and y from -0.9 to 0.9
static void buildSlopedSquare(TriangleMesh &mesh) {
    static const double X[4] = {-0.9, 0.9, 0.9, -0.9};
    static const double Y[4] = {-0.9, -0.9, 0.9, 0.9};
    static const int INDEXES[6] = {0, 1, 2, 0, 2, 3};
    mesh.initVertexPositionsArray(4);
    for ( int i = 0; i < 4; i++ ) {
        mesh.getVertexPositions().set(3*i, X[i]);
        mesh.getVertexPositions().set(3*i+1, Y[i]);
        mesh.getVertexPositions().set(3*i+2, HEIGHT + SLOPE*X[i]);
    }
    mesh.initTriangleArrays(2);
    for ( int j = 0; j < 6; j++ ) {
        mesh.getTriangleIndexes().set(j, INDEXES[j]);
    }
}

static int countMissedVoxels(int nx, int ny, int nz) {
    TriangleMesh mesh;
    buildSlopedSquare(mesh);
    VoxelVolume volume;
    volume.init(nx, ny, nz);
    Voxelization::doVoxelization(mesh, volume, Matrix4x4d::identityMatrix(), nullptr);
    int missed = 0;
    for ( int i = 0; i < 100; i++ ) {
        for ( int j = 0; j < 100; j++ ) {
            const double x = -0.89 + 0.0178*i;
            const double y = -0.89 + 0.0178*j;
            if ( volume.getVoxelAtPosition(x, y, HEIGHT + SLOPE*x) == 0 ) {
                missed++;
            }
        }
    }
    return missed;
}

TEST(VoxelizationTest, FillsEveryVoxelCrossedByTheMesh) {
    // 1. Arrange
    static const int SIZES[4][3] = {{16, 16, 16}, {32, 32, 3}, {3, 32, 32}, {32, 3, 32}};

    for ( int i = 0; i < 4; i++ ) {
        // Action
        const int missed = countMissedVoxels(SIZES[i][0], SIZES[i][1], SIZES[i][2]);

        // Assert
        EXPECT_EQ(0, missed);
    }
}
