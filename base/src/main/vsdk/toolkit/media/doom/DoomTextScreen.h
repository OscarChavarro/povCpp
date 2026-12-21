#ifndef __VSDK_DOOM_TEXT_SCREEN__
#define __VSDK_DOOM_TEXT_SCREEN__

#include "java/util/ArrayList.txx"

/**
A screen of the text mode of the PC, as the Doom engine shows it when it ends (the ENDOOM lump of Doom, ENDTEXT of
Heretic and Hexen, ENDSTRF of Strife): 25 rows of 80 cells, each one with a character of the code page 437 and an
attribute with the colors of the character and of its background, and the blink.
*/
class DoomTextScreen
{
  public:
    static constexpr int WIDTH = 80;
    static constexpr int HEIGHT = 25;

  private:
    // A character and its attribute for each cell, row by row
    java::ArrayList<unsigned char> cells;

  public:
    /**
    cells has the character and the attribute of each of the WIDTH * HEIGHT cells, row by row
    */
    explicit DoomTextScreen(const java::ArrayList<unsigned char> &inCells);

    int getCharacter(int x, int y) const;
    int getAttribute(int x, int y) const;
    int getForeground(int x, int y) const;
    int getBackground(int x, int y) const;
    bool isBlinking(int x, int y) const;
    java::ArrayList<unsigned char> toBytes() const;
};

inline DoomTextScreen::DoomTextScreen(const java::ArrayList<unsigned char> &inCells)
    : cells(inCells)
{
}

/**
The character of the cell, in the code page 437
*/
inline int DoomTextScreen::getCharacter(int x, int y) const
{
    return cells.get(2 * (y * WIDTH + x));
}

/**
The attribute of the cell: the color of the character in the low 4 bits, the color of the background in the next
3 and the blink in the high one
*/
inline int DoomTextScreen::getAttribute(int x, int y) const
{
    return cells.get(2 * (y * WIDTH + x) + 1);
}

/**
The color of the character, from 0 to 15 in the palette of the text mode
*/
inline int DoomTextScreen::getForeground(int x, int y) const
{
    return getAttribute(x, y) & 0x0F;
}

/**
The color of the background, from 0 to 7
*/
inline int DoomTextScreen::getBackground(int x, int y) const
{
    return (getAttribute(x, y) >> 4) & 0x07;
}

inline bool DoomTextScreen::isBlinking(int x, int y) const
{
    return (getAttribute(x, y) & 0x80) != 0;
}

/**
The character and the attribute of each cell, row by row, as the memory
of the text mode of the PC keeps them (a VgaTextScreenDump)
*/
inline java::ArrayList<unsigned char> DoomTextScreen::toBytes() const
{
    return cells;
}

#endif
