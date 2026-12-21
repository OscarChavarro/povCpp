#ifndef __VSDK_DOOM_COLOR_MAP__
#define __VSDK_DOOM_COLOR_MAP__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"

/**
One light map of the Doom engine: the index of the palette that each of the 256 indexes of the palette becomes
under one level of light, or tinted (one of the maps of the COLORMAP lump).
*/
class DoomColorMap
{
  private:
    java::ArrayList<unsigned char> indexes;

  public:
    /**
    C++ port note: a map without indexes, which java::ArrayList needs to hold maps
    */
    // Only used by ArrayList
    DoomColorMap();
    /**
    indexes has DoomColorMaps::COLORS indexes
    */
    explicit DoomColorMap(const java::ArrayList<unsigned char> &inIndexes);
    int getIndex(int color) const;
    /**
    C++ port note: the new palette is owned by the caller
    */
    RGBColorPalette *remap(const RGBColorPalette &palette) const;
};

inline DoomColorMap::DoomColorMap()
    : indexes()
{
}

inline DoomColorMap::DoomColorMap(const java::ArrayList<unsigned char> &inIndexes)
    : indexes(inIndexes)
{
}

/**
The index of the palette that the map gives to the index color
*/
inline int DoomColorMap::getIndex(int color) const
{
    return indexes.get(color);
}

/**
The palette that the map gives: its color i is the color of the palette
at the index that the map gives to i, as the Doom engine draws a texel i
under this light
@param palette a palette of DoomColorMaps::COLORS colors (one of PLAYPAL)
@return a new palette, of the same size
*/
inline RGBColorPalette *DoomColorMap::remap(const RGBColorPalette &palette) const
{
    RGBColorPalette *remapped = new RGBColorPalette();
    const int count = static_cast<int>(indexes.size());
    remapped->init(count);
    for (int i = 0; i < count; i++)
    {
        const ColorRgb *color = palette.getColorAt(getIndex(i));
        remapped->setColorAt(i, color->r(), color->g(), color->b());
        delete color;
    }
    return remapped;
}

#endif
