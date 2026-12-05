#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <gtest/gtest.h>
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBAPixel.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"

namespace {

class MemoryOutputStream : public java::OutputStream {
  public:
    std::vector<unsigned char> bytes;

    void write(int value) override { bytes.push_back(static_cast<unsigned char>(value)); }
    void write(const unsigned char *buffer, int offset, int length) override {
        bytes.insert(bytes.end(), buffer + offset, buffer + offset + length);
    }
    void flush() override {}
    void close() override {}
};

java::String headerOf(const std::vector<unsigned char> &bytes, int lines) {
    size_t end = 0;
    for ( int found = 0; end < bytes.size() && found < lines; end++ ) {
        if ( bytes[end] == '\n' ) {
            found++;
        }
    }
    return java::String(std::string(bytes.begin(), bytes.begin() + static_cast<long>(end)).c_str());
}

}

TEST(ImagePersistenceTest, ExportPpmToStreamMatchesExportToFile) {
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(3, 2);
    image.putPixel(0, 0, (char)255, 0, 0);
    image.putPixel(2, 1, 0, (char)128, (char)200);

    java::String path = java::String(testing::TempDir().c_str()) + "vitral_ppm_stream.ppm";
    java::File file(path.c_str());
    ASSERT_TRUE(ImagePersistence::exportPPM(file, &image));
    std::vector<unsigned char> fileBytes;
    MemoryOutputStream os;
    {
        java::FileInputStream fis(path.c_str());
        for ( int c = fis.read(); c >= 0; c = fis.read() ) {
            fileBytes.push_back(static_cast<unsigned char>(c));
        }
    }
    std::remove(path.c_str());

    // Action
    const bool exported = ImagePersistence::exportPPM(os, &image);

    // Assert
    ASSERT_TRUE(exported);
    EXPECT_EQ(fileBytes, os.bytes);

    // Action
    // Header, then the rows from the top (y = 0)
    const java::String header = headerOf(os.bytes, 4);

    // Assert
    ASSERT_EQ(static_cast<size_t>(header.length()) + 18, os.bytes.size());
    EXPECT_EQ(255, os.bytes[header.length()]);
    EXPECT_EQ(128, os.bytes[header.length() + 9 + 6 + 1]);
    EXPECT_EQ(200, os.bytes[header.length() + 9 + 6 + 2]);
}

TEST(ImagePersistenceTest, ExportPngToStreamMatchesExportToFileAndReadsBack) {
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(5, 3);
    for ( int y = 0; y < 3; y++ ) {
        for ( int x = 0; x < 5; x++ ) {
            image.putPixel(x, y, (char)(40 * x), (char)(100 * y), (char)(x * y + 7));
        }
    }

    java::String path = java::String(testing::TempDir().c_str()) + "vitral_png_stream.png";
    java::File file(path.c_str());
    if ( !ImagePersistence::exportPNG(file, &image) ) {
        GTEST_SKIP() << "Built without PNG support";
    }
    std::vector<unsigned char> fileBytes;
    MemoryOutputStream os;
    const unsigned char signature[8] = {137, 'P', 'N', 'G', '\r', '\n', 26, '\n'};
    RGBPixel expected;
    RGBPixel actual;
    {
        java::FileInputStream fis(path.c_str());
        for ( int c = fis.read(); c >= 0; c = fis.read() ) {
            fileBytes.push_back(static_cast<unsigned char>(c));
        }
    }

    // Action
    const bool exported = ImagePersistence::exportPNG(os, &image);

    // Assert
    ASSERT_TRUE(exported);
    EXPECT_EQ(fileBytes, os.bytes);
    ASSERT_GE(os.bytes.size(), 8u);
    EXPECT_EQ(0, std::memcmp(signature, os.bytes.data(), 8));

    // Action
    RGBImageUncompressed *imported = ImagePersistence::importRGB(file);
    std::remove(path.c_str());

    // Assert
    ASSERT_NE(nullptr, imported);
    ASSERT_EQ(5, imported->getXSize());
    ASSERT_EQ(3, imported->getYSize());
    for ( int y = 0; y < 3; y++ ) {
        for ( int x = 0; x < 5; x++ ) {
            image.getPixelRgb(x, y, &expected);
            imported->getPixelRgb(x, y, &actual);
            EXPECT_EQ(expected.r, actual.r) << "pixel " << x << ", " << y;
            EXPECT_EQ(expected.g, actual.g) << "pixel " << x << ", " << y;
            EXPECT_EQ(expected.b, actual.b) << "pixel " << x << ", " << y;
        }
    }
    delete imported;
}

TEST(ImagePersistenceTest, ImportRGBAReadsPngPixelsAsOpaque)
{
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(3, 2);
    image.putPixel(0, 0, (char)255, 0, 0);
    image.putPixel(2, 1, 0, 0, (char)200);
    java::String path = java::String(testing::TempDir().c_str()) + "vitral_import_rgba.png";
    java::File file(path.c_str());
    if ( !ImagePersistence::exportPNG(file, &image) ) {
        GTEST_SKIP() << "Built without PNG support";
    }
    RGBAPixel pixel;

    // Action
    RGBAImageUncompressed* imported = ImagePersistence::importRGBA(file);
    std::remove(path.c_str());

    // Assert
    ASSERT_NE(nullptr, imported);
    EXPECT_EQ(3, imported->getXSize());
    EXPECT_EQ(2, imported->getYSize());

    // Action
    imported->getPixelRgba(0, 0, &pixel);

    // Assert
    EXPECT_EQ(255, (unsigned char)pixel.r);
    EXPECT_EQ(0, (unsigned char)pixel.g);
    EXPECT_EQ(255, (unsigned char)pixel.a);

    // Action
    imported->getPixelRgba(2, 1, &pixel);

    // Assert
    EXPECT_EQ(200, (unsigned char)pixel.b);
    EXPECT_EQ(255, (unsigned char)pixel.a);
    delete imported;
}
