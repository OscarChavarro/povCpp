#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <string>

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/HudIcon.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/HudIconTest.java`.
A head-up display icon: its interaction area, in a viewport of 640x480
pixels, its HTML map tag and the drawing of its image over another one.

C++ port note: the icon owns its image, so each icon is given its own.
*/

namespace {

Camera cameraWithViewport()
{
    Camera camera;
    camera.updateViewportResize(640, 480);
    return camera;
}

/**
@return an image of 2x1 pixels, opaque red and opaque blue, or with a
transparent second pixel
*/
RGBAImageUncompressed* redAndBlue(bool transparentBlue)
{
    RGBAImageUncompressed* image = new RGBAImageUncompressed();
    image->init(2, 1);
    image->putPixel(0, 0, (char)255, 0, 0, (char)255);
    image->putPixel(1, 0, 0, 0, (char)255, transparentBlue ? 0 : (char)255);
    return image;
}

/**
@return the color of a pixel as "r,g,b" with values from 0 to 255
*/
std::string color(const RGBImageUncompressed& image, int x, int y)
{
    RGBPixel p;
    image.getPixelRgb(x, y, &p);
    return std::to_string((unsigned char)p.r) + "," +
        std::to_string((unsigned char)p.g) + "," +
        std::to_string((unsigned char)p.b);
}

/**
Writes an uncompressed Targa file of 2x1 pixels with alpha.
@return the name of the file
*/
std::string targaFile()
{
    std::string name = testing::TempDir() + "hudIcon.tga";
    const unsigned char bytes[] = {
        0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        2, 0, 1, 0, 32, 8,
        0, 0, 255, 255,
        255, 0, 0, 255
    };
    std::ofstream out(name.c_str(), std::ios::binary);
    out.write((const char*)bytes, sizeof(bytes));
    return name;
}

}

TEST(HudIconTest, given_iconWithoutImage_when_created_then_keepsItsGeometryAndKey)
{
    // Action
    HudIcon icon(10, 20, 30, 40, nullptr, KeyEvent::KEY_A);

    // Assert
    EXPECT_EQ(icon.getX(), 10);
    EXPECT_EQ(icon.getY(), 20);
    EXPECT_EQ(icon.getKeyEvent(), static_cast<int>(KeyEvent::KEY_A));
    EXPECT_EQ(icon.getImage(), nullptr);
    EXPECT_STREQ(icon.toString().c_str(),
        "ICON -> x:10 y: 20 xSize: 30 ySize: 40 img: null keyEvent: KEY_A\n");
}

TEST(HudIconTest, given_missingImageFile_when_creatingTheIcon_then_hasNoImage)
{
    // Action
    HudIcon icon(0, 0, 0, 0, "missingHudIconImage.png", KeyEvent::KEY_A);

    // Assert
    EXPECT_EQ(icon.getImage(), nullptr);
    EXPECT_TRUE(icon.doIntersection(0, 0, cameraWithViewport()));
    EXPECT_FALSE(icon.doIntersection(1, 0, cameraWithViewport()));
}

TEST(HudIconTest, given_imageFile_when_creatingTheIcon_then_missingSizesAreTakenFromTheImage)
{
    // 1. Arrange
    std::string filename = targaFile();

    // Action
    HudIcon fromImage(10, 20, 0, 0, filename.c_str(), KeyEvent::KEY_A);
    HudIcon wide(10, 20, 30, 0, filename.c_str(), KeyEvent::KEY_A);
    // Java deletes the file when the virtual machine exits
    remove(filename.c_str());

    // Assert
    ASSERT_NE(fromImage.getImage(), nullptr);
    EXPECT_EQ(fromImage.getImage()->getXSize(), 2);
    EXPECT_EQ(fromImage.getImage()->getYSize(), 1);
    EXPECT_STREQ(fromImage.toString().c_str(),
        "ICON -> x:10 y: 20 xSize: 2 ySize: 1 img: LOADED keyEvent: KEY_A\n");
    EXPECT_STREQ(wide.toString().c_str(),
        "ICON -> x:10 y: 20 xSize: 30 ySize: 1 img: LOADED keyEvent: KEY_A\n");
}

TEST(HudIconTest, given_icon_when_testingPoints_then_itsBordersAreInside)
{
    // 1. Arrange
    HudIcon icon(10, 20, 30, 40, nullptr, KeyEvent::KEY_A);
    Camera camera = cameraWithViewport();

    // Action
    bool corner = icon.doIntersection(10, 20, camera);
    bool oppositeCorner = icon.doIntersection(40, 60, camera);
    bool right = icon.doIntersection(41, 60, camera);
    bool above = icon.doIntersection(25, 19, camera);

    // Assert
    EXPECT_TRUE(corner);
    EXPECT_TRUE(oppositeCorner);
    EXPECT_FALSE(right);
    EXPECT_FALSE(above);
}

TEST(HudIconTest, given_negativePosition_when_testingPoints_then_isMeasuredFromTheRightAndBottomBorders)
{
    // 1. Arrange
    HudIcon icon(-10, -20, 30, 40, nullptr, KeyEvent::KEY_A);
    Camera camera = cameraWithViewport();

    // Action
    bool corner = icon.doIntersection(600, 420, camera);
    bool oppositeCorner = icon.doIntersection(630, 460, camera);
    bool left = icon.doIntersection(599, 420, camera);

    // Assert
    EXPECT_TRUE(corner);
    EXPECT_TRUE(oppositeCorner);
    EXPECT_FALSE(left);
}

TEST(HudIconTest, given_gravity_when_testingPointsNearTheIcon_then_theyAreInside)
{
    // 1. Arrange
    HudIcon icon(10, 20, 30, 40, nullptr, KeyEvent::KEY_A);
    Camera camera = cameraWithViewport();

    // Action
    bool nearby = icon.doIntersection(5, 20, camera);
    bool nearWithGravity = icon.doIntersectionWithGravity(5, 20, 5, camera);
    bool farWithGravity = icon.doIntersectionWithGravity(4, 20, 5, camera);
    bool insideWithNegativeGravity = icon.doIntersectionWithGravity(10, 20, -5, camera);

    // Assert
    EXPECT_FALSE(nearby);
    EXPECT_TRUE(nearWithGravity);
    EXPECT_FALSE(farWithGravity);
    EXPECT_TRUE(insideWithNegativeGravity);
}

TEST(HudIconTest, given_iconWithoutSize_when_testingPoints_then_usesTheSizeOfItsImage)
{
    // 1. Arrange
    HudIcon icon(10, 20, 0, 0, nullptr, KeyEvent::KEY_A);
    HudIcon fromRight(-1, 0, 0, 0, nullptr, KeyEvent::KEY_A);
    Camera camera = cameraWithViewport();
    icon.setImage(redAndBlue(false));
    fromRight.setImage(redAndBlue(false));

    // Action
    bool oppositeCorner = icon.doIntersection(12, 21, camera);
    bool right = icon.doIntersection(13, 21, camera);
    bool fromRightCorner = fromRight.doIntersection(637, 0, camera);
    bool fromRightLeft = fromRight.doIntersection(636, 0, camera);

    // Assert
    EXPECT_TRUE(oppositeCorner);
    EXPECT_FALSE(right);
    EXPECT_TRUE(fromRightCorner);
    EXPECT_FALSE(fromRightLeft);
    EXPECT_NE(std::string(icon.toString().c_str()).find("img: LOADED"), std::string::npos);
}

TEST(HudIconTest, given_icon_when_writingItsMapTag_then_linksTheNameOfItsKey)
{
    // 1. Arrange
    HudIcon icon(10, 20, 30, 40, nullptr, KeyEvent::KEY_A);

    // Action
    java::String tag = icon.getMapTag("http://host/key?");

    // Assert
    EXPECT_STREQ(tag.c_str(), "    <AREA SHAPE=\"rect\" COORDS=\"10, 20, 40, 60\" "
        "HREF=\"http://host/key?KEY_A\" style=\"cursor: default;\"/>");
}

TEST(HudIconTest, given_icon_when_drawingOverAnImage_then_writesOnlyItsOpaquePixels)
{
    // 1. Arrange
    HudIcon icon(1, 2, 0, 0, nullptr, KeyEvent::KEY_A);
    RGBImageUncompressed output;
    output.init(4, 4);
    icon.setImage(redAndBlue(true));

    // Action
    icon.overWritePixels(&output);

    // Assert
    EXPECT_EQ(color(output, 1, 2), "255,0,0");
    EXPECT_EQ(color(output, 2, 2), "0,0,0");
}

TEST(HudIconTest, given_iconOverTheBorder_when_drawingOverAnImage_then_skipsThePixelsOutsideIt)
{
    // 1. Arrange
    HudIcon border(3, 3, 0, 0, nullptr, KeyEvent::KEY_A);
    HudIcon fromCorner(-1, -1, 0, 0, nullptr, KeyEvent::KEY_A);
    HudIcon withoutImage(0, 0, 0, 0, nullptr, KeyEvent::KEY_A);
    RGBImageUncompressed output;
    output.init(4, 4);
    border.setImage(redAndBlue(false));
    fromCorner.setImage(redAndBlue(false));

    // Action
    border.overWritePixels(&output);
    fromCorner.overWritePixels(&output);
    withoutImage.overWritePixels(&output);

    // Assert
    EXPECT_EQ(color(output, 3, 3), "255,0,0");
    EXPECT_EQ(color(output, 1, 2), "255,0,0");
    EXPECT_EQ(color(output, 2, 2), "0,0,255");
    EXPECT_EQ(color(output, 0, 0), "0,0,0");
}
