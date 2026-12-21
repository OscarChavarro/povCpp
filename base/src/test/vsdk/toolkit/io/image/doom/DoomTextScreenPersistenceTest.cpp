#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomTextScreenPersistence.h"
#include "vsdk/toolkit/media/doom/DoomTextScreen.h"

/**
The tests of DoomTextScreenPersistence, with their helpers.
*/
class DoomTextScreenPersistenceTest : public ::testing::Test
{
  protected:
    /**
    A lump of size bytes, all spaces with a white character on black, but the cell of the column x and the row y
    */
    static java::ArrayList<unsigned char> lumpOf(int size, int x, int y, int character, int attribute);

    static DoomTextScreen *read(const java::ArrayList<unsigned char> &bytes);
};

java::ArrayList<unsigned char> DoomTextScreenPersistenceTest::lumpOf(int size, int x, int y, int character,
                                                                      int attribute)
{
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < size; i++)
    {
        bytes.add(static_cast<unsigned char>(i % 2 == 0 ? ' ' : 0x07));
    }
    const int cell = 2 * (y * DoomTextScreen::WIDTH + x);
    if (cell + 1 < size)
    {
        bytes.get(cell) = static_cast<unsigned char>(character);
        bytes.get(cell + 1) = static_cast<unsigned char>(attribute);
    }
    return bytes;
}

DoomTextScreen *DoomTextScreenPersistenceTest::read(const java::ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    DoomTextScreen *screen = nullptr;
    try
    {
        screen = DoomTextScreenPersistence::importTextScreen(*in, static_cast<int>(bytes.size()));
    }
    catch (const java::IOException &)
    {
        screen = nullptr;
    }
    delete in;
    return screen;
}

TEST_F(DoomTextScreenPersistenceTest, ReadsTheCharacterAndTheColorsOfEachCell)
{
    // Arrange: a blinking yellow 'D' on blue at the column 79 of the row 24
    const java::ArrayList<unsigned char> bytes = lumpOf(DoomTextScreenPersistence::SIZE, 79, 24, 'D', 0x9E);

    // Action
    DoomTextScreen *screen = read(bytes);

    // Assert
    ASSERT_NE(nullptr, screen);
    EXPECT_EQ('D', screen->getCharacter(79, 24));
    EXPECT_EQ(0x0E, screen->getForeground(79, 24));
    EXPECT_EQ(1, screen->getBackground(79, 24));
    EXPECT_TRUE(screen->isBlinking(79, 24));
    EXPECT_EQ(' ', screen->getCharacter(0, 0));
    EXPECT_FALSE(screen->isBlinking(0, 0));
    delete screen;
}

TEST_F(DoomTextScreenPersistenceTest, ALumpShorterThanAScreenIsNotRead)
{
    // Arrange
    const java::ArrayList<unsigned char> bytes = lumpOf(DoomTextScreenPersistence::SIZE - 1, 0, 0, ' ', 0x07);

    // Action
    DoomTextScreen *screen = read(bytes);

    // Assert
    EXPECT_EQ(nullptr, screen);
}
