#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/background/FixedBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

static const int WIDTH = 60;
static const int HEIGHT = 40;

// Red and green grow with the column and the row
static void fillGradient(RGBAImageUncompressed &image, int width, int height) {
    image.init(width, height);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            image.putPixel(x, y, (char)(4*x), (char)(4*y), (char)255, (char)255);
        }
    }
}

static void placeCamera(Camera &camera) {
    camera.setPosition(Vector3Dd(3, -2, 1));
    camera.setFov(50);
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 4, 2));
    camera.updateViewportResize(WIDTH, HEIGHT);
}

static void expectBlack(const ColorRgb &color) {
    EXPECT_DOUBLE_EQ(0.0, color.r());
    EXPECT_DOUBLE_EQ(0.0, color.g());
    EXPECT_DOUBLE_EQ(0.0, color.b());
}

// An image of the size of the viewport is seen pixel by pixel
TEST(FixedBackgroundTest, GivesThePixelOfEachProjector) {
    // 1. Arrange
    const int pixels[][2] = {{0, 0}, {59, 0}, {0, 39}, {59, 39}, {30, 20}, {17, 5}};
    Camera camera;
    RGBAImageUncompressed image;
    placeCamera(camera);
    fillGradient(image, WIDTH, HEIGHT);
    FixedBackground background(&camera, &image);

    for ( int i = 0; i < 6; i++ ) {
        const Vector3Dd direction =
            CameraRaySampler(camera).generateRay(pixels[i][0], pixels[i][1]).getDirection().multiply(3);

        // Action
        const ColorRgb color = background.colorInDireccion(direction);

        // Assert
        EXPECT_NEAR(pixels[i][0], color.r()*255/4, 1.0e-6);
        EXPECT_NEAR(pixels[i][1], color.g()*255/4, 1.0e-6);
        EXPECT_NEAR(1.0, color.b(), 1.0e-9);
    }
}

TEST(FixedBackgroundTest, StretchesASmallerImage) {
    // 1. Arrange
    Camera camera;
    RGBAImageUncompressed image;
    placeCamera(camera);
    fillGradient(image, WIDTH/2, HEIGHT/4);
    FixedBackground background(&camera, &image);

    // Action
    const ColorRgb color = background.colorInDireccion(CameraRaySampler(camera).generateRay(20, 16).getDirection());

    // Assert
    EXPECT_NEAR(10.0, color.r()*255/4, 1.0e-6);
    EXPECT_NEAR(4.0, color.g()*255/4, 1.0e-6);
}

TEST(FixedBackgroundTest, IsBlackOutsideTheViewport) {
    // 1. Arrange
    const int pixels[][2] = {{-2, 20}, {62, 20}, {30, -3}, {30, 42}};
    Camera camera;
    RGBAImageUncompressed image;
    placeCamera(camera);
    fillGradient(image, WIDTH, HEIGHT);
    FixedBackground background(&camera, &image);

    for ( int i = 0; i < 4; i++ ) {
        // Action
        const ColorRgb color = background.colorInDireccion(
            CameraRaySampler(camera).generateRay(pixels[i][0], pixels[i][1]).getDirection());

        // Assert
        expectBlack(color);
    }
}

TEST(FixedBackgroundTest, IsBlackBehindTheCamera) {
    // 1. Arrange
    Camera camera;
    RGBAImageUncompressed image;
    placeCamera(camera);
    fillGradient(image, WIDTH, HEIGHT);
    FixedBackground background(&camera, &image);

    // Action
    const ColorRgb behind = background.colorInDireccion(camera.getFront().multiply(-1));
    const ColorRgb aside = background.colorInDireccion(camera.getLeft());

    // Assert
    expectBlack(behind);
    expectBlack(aside);
}
