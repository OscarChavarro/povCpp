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
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/image/ImagePersistenceTarga.h"
#include "vsdk/toolkit/media/RGBAImageCompressed.h"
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
#ifndef VITRAL_WITH_PNG
    GTEST_SKIP() << "Built without PNG support";
#endif
    ASSERT_TRUE(ImagePersistence::exportPNG(file, &image));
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
#ifndef VITRAL_WITH_PNG
    GTEST_SKIP() << "Built without PNG support";
#endif
    ASSERT_TRUE(ImagePersistence::exportPNG(file, &image));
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

namespace {

java::String writtenFile(const char *name, const std::vector<unsigned char> &content) {
    java::String path = java::String(testing::TempDir().c_str()) + name;
    std::FILE *fd = std::fopen(path.c_str(), "wb");
    if ( fd != nullptr ) {
        std::fwrite(content.data(), 1, content.size(), fd);
        std::fclose(fd);
    }
    return path;
}

std::vector<unsigned char> textBytes(const char *text) {
    return std::vector<unsigned char>(text, text + std::strlen(text));
}

std::string rgbOf(RGBImageUncompressed *image, int x, int y) {
    RGBPixel *p = image->getPixelRgb(x, y);
    const std::string text = std::to_string(p->r & 0xff) + " " +
        std::to_string(p->g & 0xff) + " " + std::to_string(p->b & 0xff);
    delete p;
    return text;
}

std::string rgbaOf(RGBAImageUncompressed *image, int x, int y) {
    RGBAPixel p;
    image->getPixelRgba(x, y, &p);
    return std::to_string(p.r & 0xff) + " " + std::to_string(p.g & 0xff) + " " +
        std::to_string(p.b & 0xff) + " " + std::to_string(p.a & 0xff);
}

std::vector<unsigned char> concatenated(std::vector<unsigned char> first,
                                        const std::vector<unsigned char> &second) {
    first.insert(first.end(), second.begin(), second.end());
    return first;
}

/// A targa header: no identification text unless given, no color map
std::vector<unsigned char> targaHeader(int idLength, int colorMapType, int type,
                                       int colorMapLength, int width, int height,
                                       int depth, int descriptor) {
    const int values[] = {idLength, colorMapType, type, 0, 0,
        colorMapLength & 0xff, colorMapLength >> 8, 24,
        0, 0, 0, 0, width & 0xff, width >> 8, height & 0xff, height >> 8,
        depth, descriptor};
    std::vector<unsigned char> out;
    for ( int value : values ) {
        out.push_back(static_cast<unsigned char>(value));
    }
    return out;
}

// A DDS header of 4x4 pixels with DXT1 blocks, and 8 bytes of blocks
std::vector<unsigned char> ddsFile() {
    std::vector<unsigned char> data(136, 0);
    std::memcpy(data.data(), "DDS ", 4);
    data[4] = 124;
    data[12] = 4;
    data[16] = 4;
    data[80] = 0x04;
    std::memcpy(data.data() + 84, "DXT1", 4);
    return data;
}

}

TEST(ImagePersistenceTest, given_ppmWithComments_when_importing_then_readsItsRowsFromTheTop) {
    // 1. Arrange
    std::vector<unsigned char> content =
        textBytes("P6\n# made by hand\n  # indented comment\n2 2\n255\n");
    for ( int i = 1; i <= 12; i++ ) {
        content.push_back(static_cast<unsigned char>(i));
    }
    java::String path = writtenFile("vitral_comments.ppm", content);

    // Action
    RGBImageUncompressed *image = ImagePersistence::importRGB(java::File(path));

    // Assert
    // The first row of the file is the top one of the image (y = 0)
    ASSERT_NE(nullptr, image);
    EXPECT_EQ(2, image->getXSize());
    EXPECT_EQ(2, image->getYSize());
    EXPECT_EQ("1 2 3", rgbOf(image, 0, 0));
    EXPECT_EQ("4 5 6", rgbOf(image, 1, 0));
    EXPECT_EQ("7 8 9", rgbOf(image, 0, 1));
    EXPECT_EQ("10 11 12", rgbOf(image, 1, 1));
    delete image;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_filesThatAreNotImages_when_importing_then_givesEmptyImages) {
    // 1. Arrange
    java::String path = writtenFile("vitral_plain.ppm", textBytes("P3\n1 1\n255\n0 0 0\n"));

    // Action
    // Java throws ImageNotRecognizedException; here the image is empty
    RGBImageUncompressed *image = ImagePersistence::importRGB(java::File(path));

    // Assert
    ASSERT_NE(nullptr, image);
    EXPECT_EQ(0, image->getXSize());
    delete image;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_uncompressedTarga_when_importing_then_skipsItsTextAndColorMap) {
    // 1. Arrange
    // 24 bits, rows from the bottom, an identification text of 2 bytes
    // and a color map of 2 entries of 3 bytes that is not used
    std::vector<unsigned char> header = targaHeader(2, 1, 2, 2, 2, 2, 24, 0);
    java::String path = writtenFile("vitral_rgb.tga", concatenated(header, {
        'i', 'd', 9, 9, 9, 9, 9, 9,
        3, 2, 1, 6, 5, 4,
        9, 8, 7, 12, 11, 10}));

    // Action
    RGBImageUncompressed *image = ImagePersistence::importRGB(java::File(path));
    RGBAImageUncompressed *imageRgba = ImagePersistence::importRGBA(java::File(path));

    // Assert
    ASSERT_NE(nullptr, image);
    ASSERT_NE(nullptr, imageRgba);
    EXPECT_EQ("1 2 3", rgbOf(image, 0, 1));
    EXPECT_EQ("4 5 6", rgbOf(image, 1, 1));
    EXPECT_EQ("7 8 9", rgbOf(image, 0, 0));
    EXPECT_EQ("10 11 12", rgbOf(image, 1, 0));
    EXPECT_EQ("10 11 12 255", rgbaOf(imageRgba, 1, 0));
    delete image;
    delete imageRgba;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_runLengthTargaFromTheTop_when_importing_then_expandsItsPackets) {
    // 1. Arrange
    // 32 bits, rows from the top: a pixel repeated 3 times and 2 pixels
    std::vector<unsigned char> header = targaHeader(0, 0, 10, 0, 5, 1, 32, 0x28);
    java::String path = writtenFile("vitral_rle.tga", concatenated(header, {
        0x82, 3, 2, 1, 128,
        0x01, 6, 5, 4, 255, 9, 8, 7, 0}));
    ImagePersistenceTarga targa;

    // Action
    RGBAImageUncompressed *image = targa.importRGBA(java::File(path));
    RGBImageUncompressed *imageRgb = targa.importRGB(java::File(path));

    // Assert
    ASSERT_NE(nullptr, image);
    ASSERT_NE(nullptr, imageRgb);
    EXPECT_EQ(5, targa.getXSize());
    EXPECT_EQ(1, targa.getYSize());
    EXPECT_EQ(32, targa.getPixelDepth());
    EXPECT_EQ(20, targa.getTexture().size());
    EXPECT_EQ("1 2 3 128", rgbaOf(image, 0, 0));
    EXPECT_EQ("1 2 3 128", rgbaOf(image, 2, 0));
    EXPECT_EQ("4 5 6 255", rgbaOf(image, 3, 0));
    EXPECT_EQ("7 8 9 0", rgbaOf(image, 4, 0));
    EXPECT_EQ("7 8 9", rgbOf(imageRgb, 4, 0));
    delete image;
    delete imageRgb;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_unsupportedOrTruncatedTargas_when_importing_then_givesNoImage) {
    // 1. Arrange
    // Java throws ImageNotRecognizedException; here the image is null
    java::String paths[] = {
        writtenFile("vitral_mapped.tga", targaHeader(0, 1, 1, 0, 1, 1, 8, 0)),
        writtenFile("vitral_mappedrle.tga", targaHeader(0, 1, 9, 0, 1, 1, 8, 0)),
        writtenFile("vitral_gray.tga", targaHeader(0, 0, 3, 0, 1, 1, 8, 0)),
        writtenFile("vitral_grayrle.tga", targaHeader(0, 0, 11, 0, 1, 1, 8, 0)),
        writtenFile("vitral_unknown.tga", targaHeader(0, 0, 5, 0, 1, 1, 24, 0)),
        writtenFile("vitral_depth.tga", targaHeader(0, 0, 2, 0, 1, 1, 16, 0)),
        writtenFile("vitral_short.tga", concatenated(targaHeader(0, 0, 2, 0, 2, 2, 24, 0), {1, 2, 3})),
        writtenFile("vitral_shortrle.tga", concatenated(targaHeader(0, 0, 10, 0, 2, 2, 24, 0), {0x81, 1, 2, 3})),
        writtenFile("vitral_header.tga", {0, 0, 2})};
    ImagePersistenceTarga targa;

    for ( const java::String &path : paths ) {
        // Action
        RGBImageUncompressed *image = targa.importRGB(java::File(path));

        // Assert
        EXPECT_EQ(nullptr, image) << path.c_str();
        delete image;
        std::remove(path.c_str());
    }
}

TEST(ImagePersistenceTest, given_ddsFiles_when_importing_then_keepsTheirCompressedBlocks) {
    // 1. Arrange
    std::vector<unsigned char> content = ddsFile();
    content[16] = 8;
    content[87] = '5';
    content.resize(128 + 32, 0);
    content[128] = 7;
    java::String path = writtenFile("vitral_image.dds", content);

    // Action
    Image *image = ImagePersistence::importImage(java::File(path));

    // Assert
    RGBAImageCompressed *compressed = dynamic_cast<RGBAImageCompressed *>(image);
    ASSERT_NE(nullptr, compressed);
    EXPECT_EQ(8, compressed->getXSize());
    EXPECT_EQ(4, compressed->getYSize());
    const int dxt5 = RGBAImageCompressed::COMPRESSION_DXT5;
    EXPECT_EQ(dxt5, compressed->getCompressionFormat());
    EXPECT_EQ(7, compressed->getRawImage()[0]);
    delete image;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_wrongDdsFiles_when_importing_then_givesNoImage) {
    // 1. Arrange
    std::vector<std::vector<unsigned char>> files(6, ddsFile());
    files[0].resize(100);
    files[1][3] = 'X';
    files[2][4] = 100;
    files[3][80] = 0x40;
    files[4][87] = '2';
    files[5][16] = 8;
    java::String validPath = writtenFile("vitral_valid.dds", ddsFile());

    // Action
    Image *valid = ImagePersistence::importImage(java::File(validPath));

    // Assert
    RGBAImageCompressed *dxt1 = dynamic_cast<RGBAImageCompressed *>(valid);
    ASSERT_NE(nullptr, dxt1);
    const int expectedFormat = RGBAImageCompressed::COMPRESSION_DXT1;
    EXPECT_EQ(expectedFormat, dxt1->getCompressionFormat());
    delete valid;
    std::remove(validPath.c_str());
    for ( size_t i = 0; i < files.size(); i++ ) {
        // Java throws ImageNotRecognizedException; here there is no image
        java::String path = writtenFile("vitral_wrong.dds", files[i]);
        Image *image = ImagePersistence::importImage(java::File(path));
        EXPECT_EQ(nullptr, image) << "case " << i;
        delete image;
        std::remove(path.c_str());
    }
}
