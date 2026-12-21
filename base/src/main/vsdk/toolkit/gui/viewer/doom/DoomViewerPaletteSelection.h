#ifndef __DOOM_VIEWER_PALETTE_SELECTION__
#define __DOOM_VIEWER_PALETTE_SELECTION__

#include "java/lang/String.h"

/**
A palette of a lump of palettes (PLAYPAL), and the color of it the user
points to, as `DoomViewerElementPath` gives them. It is immutable.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerPaletteSelection`.
C++ port note: it is a value, copied where Java shares the reference.
*/
class DoomViewerPaletteSelection {
private:
    java::String lump;
    int palette;
    int color;

public:
    /**
    @param lump the name of the lump, such as `"PLAYPAL"`
    @param palette the index of the palette in the lump
    @param color the index of the selected color, or -1 for none
    */
    DoomViewerPaletteSelection(const java::String& lump, int palette,
                               int color);

    const java::String& getLump() const;
    int getPalette() const;
    int getColor() const;
    java::String getPaletteName() const;
};

inline DoomViewerPaletteSelection::DoomViewerPaletteSelection(
    const java::String& inLump, int inPalette, int inColor)
    : lump(inLump), palette(inPalette), color(inColor)
{
}

inline const java::String& DoomViewerPaletteSelection::getLump() const
{
    return lump;
}

inline int DoomViewerPaletteSelection::getPalette() const
{
    return palette;
}

/**
@return the index of the selected color, or -1 for none
*/
inline int DoomViewerPaletteSelection::getColor() const
{
    return color;
}

/**
@return the name of the palette in a HUD, such as `"palette[0]"`
*/
inline java::String DoomViewerPaletteSelection::getPaletteName() const
{
    return java::String("palette[") +
        java::String::valueOf(static_cast<long>(palette)) + "]";
}

#endif
