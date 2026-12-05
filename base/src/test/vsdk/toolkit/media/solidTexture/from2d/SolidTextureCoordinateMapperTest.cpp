#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapper.h"

static const int WIDTH = 8;
static const int HEIGHT = 4;

// Both ends of each axis are the same place, as the image repeats itself
static double periodicDistance(double a, double b, double period) {
    const double d = fabs(a - b);
    return d < period - d ? d : period - d;
}

static void expectMapped(const ControlledRGBAImageHDRUncompressed &image,
    double x, double y, double z, double column, double height) {
    const double tolerance = 1.0e-6;
    double u = -100;
    double v = -100;

    const bool isOutside = SolidTextureCoordinateMapper().map(x, y, z, &image, &u, &v, tolerance);

    EXPECT_FALSE(isOutside);
    EXPECT_NEAR(periodicDistance(u, column * WIDTH, WIDTH), 0.0, 3 * tolerance);
    EXPECT_NEAR(periodicDistance(v, (1 - height) * HEIGHT, HEIGHT), 0.0, 3 * tolerance);
}

// Longitude from the x axis towards z, latitude from the south pole
TEST(SolidTextureCoordinateMapperTest, SphericalMapIsLongitudeAndLatitude) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    image.allocate(WIDTH, HEIGHT);
    image.setMapType(SPHERICAL_MAP);

    // Action / Assert
    expectMapped(image, 1, 0, 0, 0.0, 0.5);
    expectMapped(image, 0, 0, 1, 0.25, 0.5);
    expectMapped(image, -1, 0, 0, 0.5, 0.5);
    expectMapped(image, -1, 1, 0, 0.5, 0.75);
    expectMapped(image, -2, 0, -2, 0.625, 0.5);
}

// Torus around the y axis with a center circle of radius 2. On that circle
// the angle around the tube is taken as zero
TEST(SolidTextureCoordinateMapperTest, TorusMapIsItsTwoAngles) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    image.allocate(WIDTH, HEIGHT);
    image.setMapType(TORUS_MAP);
    image.setImageGradient(Vector3Dd(2, 0, 0));

    // Action / Assert
    expectMapped(image, 3, 0, 0, 0.0, 0.5);
    expectMapped(image, 0, 0, 3, 0.25, 0.5);
    expectMapped(image, 2, -1, 0, 0.0, 0.25);
    expectMapped(image, 2, 0, 0, 0.0, 0.0);
    expectMapped(image, 0, 0, 2, 0.25, 0.0);
}
