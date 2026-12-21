#ifndef __DOOM_LINE_SIDE__
#define __DOOM_LINE_SIDE__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

/**
A record of the SIDEDEFS lump: the face of a line towards one sector, with
the textures of its upper, lower and middle parts and the offset of those
textures, in map units. "-" names no texture, as in the WAD.
*/
class DoomLineSide
{
  private:
    Vector2Di textureOffset;
    java::String upperTexture;
    java::String lowerTexture;
    java::String middleTexture;
    int sector;

  public:
    // Only used by ArrayList
    DoomLineSide();

    DoomLineSide(const Vector2Di &inTextureOffset, const java::String &inUpperTexture,
                 const java::String &inLowerTexture, const java::String &inMiddleTexture, int inSector);

    const Vector2Di &getTextureOffset() const;
    const java::String &getUpperTexture() const;
    const java::String &getLowerTexture() const;
    const java::String &getMiddleTexture() const;
    int getSector() const;
};

inline DoomLineSide::DoomLineSide()
    : textureOffset(), upperTexture(), lowerTexture(), middleTexture(), sector()
{
}

inline DoomLineSide::DoomLineSide(const Vector2Di &inTextureOffset, const java::String &inUpperTexture,
                                  const java::String &inLowerTexture, const java::String &inMiddleTexture, int inSector)
    : textureOffset(inTextureOffset), upperTexture(inUpperTexture), lowerTexture(inLowerTexture),
      middleTexture(inMiddleTexture), sector(inSector)
{
}

inline const Vector2Di &DoomLineSide::getTextureOffset() const
{
    return textureOffset;
}

inline const java::String &DoomLineSide::getUpperTexture() const
{
    return upperTexture;
}

inline const java::String &DoomLineSide::getLowerTexture() const
{
    return lowerTexture;
}

inline const java::String &DoomLineSide::getMiddleTexture() const
{
    return middleTexture;
}

/**
Index in DoomMap::getSectors()
*/
inline int DoomLineSide::getSector() const
{
    return sector;
}

#endif
