#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

// Relation between the voxels and the points of the cube from -1 to 1.
TEST(VoxelVolumePositionTest, AnyPointOfAVoxelHasItsIndices) {
    const double fractions[] = {0.01, 0.25, 0.5, 0.75, 0.99};
    // 1. Arrange
    VoxelVolume volume;
    volume.init(7, 5, 3);

    for ( int f = 0; f < 5; f++ ) {
        for ( int i = 0; i < 3; i++ ) {
            // Action
            const int x = volume.getNearestIFromX(2*(i + 4 + fractions[f])/7 - 1);
            const int y = volume.getNearestJFromY(2*(i + 2 + fractions[f])/5 - 1);
            const int z = volume.getNearestKFromZ(2*(i + fractions[f])/3 - 1);

            // Assert
            EXPECT_EQ(i + 4, x);
            EXPECT_EQ(i + 2, y);
            EXPECT_EQ(i, z);
        }
    }
}

TEST(VoxelVolumePositionTest, TheCenterOfAVoxelReadsAndWritesThatVoxel) {
    // 1. Arrange
    VoxelVolume volume;
    volume.init(11, 13, 9);

    for ( int i = 0; i < 11; i++ ) {
        for ( int j = 0; j < 13; j++ ) {
            for ( int k = 0; k < 9; k++ ) {
                const Vector3Dd center = volume.getVoxelPosition(i, j, k);
                const int value = 1 + (i + 11*(j + 13*k)) % 255;

                // Action
                volume.putVoxelAtPosition(center, (char)value);

                // Assert
                EXPECT_EQ(value, volume.getVoxel(i, j, k));
                EXPECT_EQ(value, volume.getVoxelAtPosition(center));
            }
        }
    }
}

TEST(VoxelVolumePositionTest, TheEndsOfTheCubeBelongToItsFirstAndLastVoxels) {
    // 1. Arrange
    VoxelVolume volume;
    volume.init(4, 4, 4);
    volume.putVoxel(0, 0, 0, (char)10);
    volume.putVoxel(3, 3, 3, (char)20);

    // Action
    const int first = volume.getVoxelAtPosition(-1, -1, -1);
    const int last = volume.getVoxelAtPosition(Vector3Dd(1, 1, 1));
    const int outside = volume.getVoxelAtPosition(Vector3Dd(1.001, 1, 1));

    // Assert
    EXPECT_EQ(10, first);
    EXPECT_EQ(20, last);
    EXPECT_EQ(0, outside);
}
