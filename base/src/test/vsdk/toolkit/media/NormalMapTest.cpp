#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/NormalMap.h"

static void expectNormal(Vector3Dd *normal, double x, double y, double z) {
    ASSERT_TRUE(normal != nullptr);
    EXPECT_NEAR(normal->x(), x, 1.0e-12);
    EXPECT_NEAR(normal->y(), y, 1.0e-12);
    EXPECT_NEAR(normal->z(), z, 1.0e-12);
    delete normal;
}

TEST(NormalMapTest, ImageWithoutInnerPixelsGivesAFlatMap) {
    // 1. Arrange
    const int sizes[][2] = {{1, 1}, {2, 2}, {2, 5}, {5, 2}};
    int k;
    int x;
    int y;

    for ( k = 0; k < 4; k++ ) {
        IndexedColorImageUncompressed heights;
        heights.init(sizes[k][0], sizes[k][1]);
        for ( y = 0; y < sizes[k][1]; y++ ) {
            for ( x = 0; x < sizes[k][0]; x++ ) {
                heights.putPixel(x, y, (char)(10 * x + 10 * y));
            }
        }
        NormalMap map;

        // Action
        map.importBumpMap(&heights, Vector3Dd(1, 1, 1));

        // Assert
        for ( y = 0; y < sizes[k][1]; y++ ) {
            for ( x = 0; x < sizes[k][0]; x++ ) {
                expectNormal(map.getNormal(x, y), 0, 0, 1);
            }
        }
    }
}

TEST(NormalMapTest, BiLinearNormalAtATinyNegativePositionIsTheFirstOne) {
    // 1. Arrange
    NormalMap map;
    map.init(2, 1);
    map.putNormal(0, 0, Vector3Dd(1, 0, 0));
    map.putNormal(1, 0, Vector3Dd(0, 1, 0));

    // Action / Assert
    expectNormal(map.getNormalBiLinear(-1.0e-18, 0.0), 1, 0, 0);
}
