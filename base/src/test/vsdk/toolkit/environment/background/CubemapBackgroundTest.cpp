#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"

TEST(CubemapBackgroundTest, AxisDirectionsChooseTheCorrespondingFaces)
{
    RGBAImageUncompressed images[6];
    const unsigned char colors[][3] = {
        {255, 0, 0}, {0, 255, 0}, {0, 0, 255},
        {255, 255, 0}, {255, 0, 255}, {0, 255, 255}
    };
    for (int i = 0; i < 6; ++i) {
        ASSERT_TRUE(images[i].init(2, 2));
        for (int y = 0; y < 2; ++y)
            for (int x = 0; x < 2; ++x)
                images[i].putPixel(x, y, colors[i][0], colors[i][1], colors[i][2], 255);
    }
    CubemapBackground background(nullptr, &images[0], &images[1], &images[2],
        &images[3], &images[4], &images[5]);
    const Vector3Dd directions[] = {
        Vector3Dd(0, 1, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, -1, 0),
        Vector3Dd(-1, 0, 0), Vector3Dd(0, 0, -1), Vector3Dd(0, 0, 1)
    };
    for (int i = 0; i < 6; ++i) {
        for (double scale : {1.0, 7.0}) {
            ColorRgb color = background.colorInDireccion(directions[i].multiply(scale));
            EXPECT_DOUBLE_EQ(colors[i][0] / 255.0, color.r());
            EXPECT_DOUBLE_EQ(colors[i][1] / 255.0, color.g());
            EXPECT_DOUBLE_EQ(colors[i][2] / 255.0, color.b());
        }
    }
}

TEST(CubemapBackgroundTest, MissingFaceAndZeroDirectionReturnBlack)
{
    CubemapBackground background(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    for (const Vector3Dd& direction : {Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0)}) {
        ColorRgb color = background.colorInDireccion(direction);
        EXPECT_DOUBLE_EQ(0, color.r());
        EXPECT_DOUBLE_EQ(0, color.g());
        EXPECT_DOUBLE_EQ(0, color.b());
    }
}
