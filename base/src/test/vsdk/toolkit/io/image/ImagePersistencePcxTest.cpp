#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/ImagePersistencePcx.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"

/**
The tests of ImagePersistencePcx.
*/
class ImagePersistencePcxTest : public ::testing::Test
{
};

TEST_F(ImagePersistencePcxTest, WritesTheHeaderTheIndexesAndThePalette)
{
    // Arrange: a 3 x 2 image whose index 0xC5 needs a run of 1, and a palette whose color i is (i, 255 - i, 7)
    java::ArrayList<unsigned char> indexes;
    const unsigned char values[] = { 1, 0xC5, 3, 0xBF, 0, 0xFF };
    for (int i = 0; i < 6; i++)
    {
        indexes.add(values[i]);
    }
    RGBColorPalette palette;
    palette.init(ImagePersistencePcx::COLORS);
    for (int i = 0; i < ImagePersistencePcx::COLORS; i++)
    {
        palette.setColorAt(i, i / 255.0, (255 - i) / 255.0, 7 / 255.0);
    }
    java::ArrayList<unsigned char> written;

    // Action
    {
        java::ByteArrayOutputStream bytes;
        FilePersistenceElement out(&bytes);
        ImagePersistencePcx::exportIndexedImage(out, indexes, 3, 2, palette);
        const unsigned char *array = bytes.toByteArray();
        for (int i = 0; i < bytes.size(); i++)
        {
            written.add(array[i]);
        }
    }

    // Assert
    const int pixels = ImagePersistencePcx::HEADER_SIZE;
    ASSERT_EQ(pixels + 8 + 1 + 3 * ImagePersistencePcx::COLORS, written.size());
    EXPECT_EQ(0x0A, written.get(0));
    EXPECT_EQ(5, written.get(1));
    EXPECT_EQ(2, written.get(8));
    EXPECT_EQ(1, written.get(10));
    EXPECT_EQ(1, written.get(65));
    EXPECT_EQ(3, written.get(66));
    EXPECT_EQ(2, written.get(68));
    const unsigned char expected[] = { 1, 0xC1, 0xC5, 3, 0xBF, 0, 0xC1, 0xFF };
    for (int i = 0; i < 8; i++)
    {
        EXPECT_EQ(expected[i], written.get(pixels + i)) << i;
    }
    EXPECT_EQ(ImagePersistencePcx::PALETTE_MARKER, written.get(pixels + 8));
    EXPECT_EQ(200, written.get(pixels + 9 + 3 * 200));
    EXPECT_EQ(55, written.get(pixels + 9 + 3 * 200 + 1));
    EXPECT_EQ(7, written.get(pixels + 9 + 3 * 200 + 2));
}
