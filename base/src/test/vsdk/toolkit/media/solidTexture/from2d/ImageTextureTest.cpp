#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/media/RGBAPixelHDR.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ImageTexture.h"

// Planar maps over the unit square of the plane xy, with an image of 8 x 4
// pixels: the center of the pixel (i, j) is at ((i + 0.5) / 8, (3.5 - j) / 4)
static const int WIDTH = 8;
static const int HEIGHT = 4;
static const double TOLERANCE = 1.0e-6;

static void setLevels(
    ControlledRGBAImageHDRUncompressed *image, int x, int y, int r, int g, int b) {
    RGBAPixelHDR pixel;

    pixel.r = (unsigned short)r;
    pixel.g = (unsigned short)g;
    pixel.b = (unsigned short)b;
    pixel.a = 0;
    image->setPixel(x, y, pixel);
}

// The levels of the pixel (i, j) are those of the first column plus i times
// the ones of `stepX` and j times the ones of `stepY`
static void buildRamp(ControlledRGBAImageHDRUncompressed *image,
    const Vector3Dd &origin, const Vector3Dd &stepX, const Vector3Dd &stepY) {
    int i;
    int j;

    image->allocate(WIDTH, HEIGHT);
    image->setImageGradient(Vector3Dd(1, -1, 0));
    for ( j = 0; j < HEIGHT; j++ ) {
        for ( i = 0; i < WIDTH; i++ ) {
            const Vector3Dd levels =
                origin.add(stepX.multiply((double)i)).add(stepY.multiply((double)j));
            setLevels(image, i, j, (int)levels.x(), (int)levels.y(), (int)levels.z());
        }
    }
}

static void buildColorRamps(ControlledRGBAImageHDRUncompressed *image) {
    buildRamp(image, Vector3Dd(0, 0, 51), Vector3Dd(20, 0, 0), Vector3Dd(0, 40, 0));
}

static void expectLevels(const ControlledRGBAImageHDRUncompressed &image,
    double x, double y, double r, double g, double b) {
    ColorRgba color(0, 0, 0, 0);

    ImageTexture().imageMap(x, y, 0, &image, &color, TOLERANCE);
    EXPECT_NEAR(255 * color.getR(), r, 0.03);
    EXPECT_NEAR(255 * color.getG(), g, 0.03);
    EXPECT_NEAR(255 * color.getB(), b, 0.03);
}

// The position of the interpolated pixel (column, row)
static double atColumn(double column) {
    return column / WIDTH;
}

static double atRow(double row) {
    return (HEIGHT - 1.0 - row) / HEIGHT;
}

TEST(ImageTextureTest, InterpolationsKeepAConstantImage) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildRamp(&image, Vector3Dd(100, 150, 200), Vector3Dd(), Vector3Dd());
    int type;
    double t;

    for ( type = NO_INTERPOLATION; type <= NORMALIZED_DIST; type++ ) {
        image.setInterpolationType(type);
        for ( t = 0.03; t < 1.0; t += 0.11 ) {
            // Action / Assert
            expectLevels(image, t, 1 - t * t, 100, 150, 200);
        }
    }
}

TEST(ImageTextureTest, InterpolationsGiveThePixelsAtTheirPositions) {
    // 1. Arrange
    const ImageToSolidTextureInterpolationTypes types[] = {
        NEAREST_NEIGHBOR, BI_LINEAR, CUBIC_SPLINE};
    ControlledRGBAImageHDRUncompressed image;
    buildColorRamps(&image);
    int k;
    int i;
    int j;

    for ( k = 0; k < 3; k++ ) {
        image.setInterpolationType(types[k]);
        for ( j = 0; j < HEIGHT; j++ ) {
            for ( i = 0; i < WIDTH; i++ ) {
                // Action / Assert
                expectLevels(image, atColumn(i), atRow(j), 20 * i, 40 * j, 51);
            }
        }
    }
}

TEST(ImageTextureTest, NearestNeighborTakesTheClosestPixel) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildColorRamps(&image);
    image.setInterpolationType(NEAREST_NEIGHBOR);

    // Action / Assert
    expectLevels(image, atColumn(3.4), atRow(2.4), 60, 80, 51);
    expectLevels(image, atColumn(3.6), atRow(2.4), 80, 80, 51);
    expectLevels(image, atColumn(3.4), atRow(2.6), 60, 120, 51);
    expectLevels(image, atColumn(2.9), atRow(1.1), 60, 40, 51);
}

// A Catmull-Rom spline reproduces linear functions, and at the middle of a
// step it is halfway
TEST(ImageTextureTest, CubicSplineInterpolatesRampsAndSteps) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed ramps;
    buildColorRamps(&ramps);
    ramps.setInterpolationType(CUBIC_SPLINE);
    ControlledRGBAImageHDRUncompressed step;
    buildRamp(&step, Vector3Dd(), Vector3Dd(), Vector3Dd());
    step.setInterpolationType(CUBIC_SPLINE);
    int i;
    int j;
    for ( j = 0; j < HEIGHT; j++ ) {
        for ( i = 4; i < WIDTH; i++ ) {
            setLevels(&step, i, j, 200, 0, 0);
        }
    }

    // Action / Assert
    expectLevels(ramps, atColumn(3.3), atRow(1.25), 66, 50, 51);
    expectLevels(step, atColumn(3.5), atRow(1.25), 100, 0, 0);
    // The spline goes under zero there, and colors are not negative
    expectLevels(step, atColumn(2.5), atRow(1.25), 0, 0, 0);
}

TEST(ImageTextureTest, RedLevelIsTheMaterialOfAColorImage) {
    // 1. Arrange
    ControlledRGBAImageHDRUncompressed image;
    buildRamp(&image, Vector3Dd(), Vector3Dd(), Vector3Dd());
    setLevels(&image, 3, 2, 31, 99, 99);
    const Vector3Dd point(3.5 / WIDTH, 1.5 / HEIGHT, 0);

    // Action
    const int material = ImageTexture().materialMap(&point, nullptr, &image, 256, TOLERANCE);
    const int repeated = ImageTexture().materialMap(&point, nullptr, &image, 10, TOLERANCE);

    // Assert
    EXPECT_EQ(material, 31);
    EXPECT_EQ(repeated, 1);
}

// The weights of the luminance are those of Rec. 601: they add up to 1
TEST(ImageTextureTest, BumpHeightIsTheLuminance) {
    // 1. Arrange
    const double steps[][3] = {{51, 0, 0}, {0, 51, 0}, {0, 0, 51}, {51, 51, 51}};
    const double weights[] = {0.299, 0.587, 0.114, 1.0};
    int k;

    for ( k = 0; k < 4; k++ ) {
        ControlledRGBAImageHDRUncompressed image;
        buildRamp(&image, Vector3Dd(), Vector3Dd(),
            Vector3Dd(steps[k][0], steps[k][1], steps[k][2]));
        Vector3Dd normal(0, 1, 0);

        // Action
        ImageTexture().bumpMap(
            3.5 / WIDTH, 2.5 / HEIGHT, 0, &image, 2.0, &normal, TOLERANCE);

        // Assert
        EXPECT_NEAR(normal.y(), cos(atan(2.0 * weights[k] / 5)), 1.0e-9);
    }
}
