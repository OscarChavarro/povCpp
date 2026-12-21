#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"

/**
The tests of DoomColorMapPersistence, with their helpers.
*/
class DoomColorMapPersistenceTest : public ::testing::Test
{
  protected:
    /**
    A lump of size bytes: the byte i is the map (i / 256) plus the color (i % 256), modulo 256
    */
    static java::ArrayList<unsigned char> lumpOf(int size);

    static DoomColorMaps *read(const java::ArrayList<unsigned char> &bytes);
};

java::ArrayList<unsigned char> DoomColorMapPersistenceTest::lumpOf(int size)
{
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < size; i++)
    {
        bytes.add(static_cast<unsigned char>((i / 256 + i % 256) & 0xFF));
    }
    return bytes;
}

DoomColorMaps *DoomColorMapPersistenceTest::read(const java::ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    DoomColorMaps *maps = nullptr;
    try
    {
        maps = DoomColorMapPersistence::importColorMaps(*in, static_cast<int>(bytes.size()));
    }
    catch (const java::IOException &)
    {
        maps = nullptr;
    }
    delete in;
    return maps;
}

TEST_F(DoomColorMapPersistenceTest, ReadsTheWholeMaps)
{
    // Arrange: 34 maps, as Doom has, and part of another one
    const java::ArrayList<unsigned char> bytes = lumpOf(34 * 256 + 100);

    // Action
    DoomColorMaps *maps = read(bytes);

    // Assert
    ASSERT_NE(nullptr, maps);
    EXPECT_EQ(34, maps->getCount());
    EXPECT_EQ(7, maps->getIndex(0, 7));
    EXPECT_EQ(40, maps->getIndex(33, 7));
    delete maps;
}

TEST_F(DoomColorMapPersistenceTest, ALumpWithoutAWholeMapIsNotRead)
{
    // Arrange
    const java::ArrayList<unsigned char> bytes = lumpOf(255);

    // Action
    DoomColorMaps *maps = read(bytes);

    // Assert
    EXPECT_EQ(nullptr, maps);
}
