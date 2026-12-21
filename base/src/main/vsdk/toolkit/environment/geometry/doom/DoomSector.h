#ifndef __DOOM_SECTOR__
#define __DOOM_SECTOR__

#include "java/lang/String.h"

/**
A record of the SECTORS lump: a region of the map with a floor and a
ceiling. Heights are in map units and
the flats are named as in the WAD. The special and the tag are kept as
numbers; each game gives them a meaning.
*/
class DoomSector
{
  private:
    int floorHeight;
    int ceilingHeight;
    java::String floorFlat;
    java::String ceilingFlat;
    int lightLevel;
    int special;
    int tag;

  public:
    // Only used by ArrayList
    DoomSector();

    DoomSector(int inFloorHeight, int inCeilingHeight, const java::String &inFloorFlat,
               const java::String &inCeilingFlat, int inLightLevel, int inSpecial, int inTag);

    int getFloorHeight() const;
    int getCeilingHeight() const;
    const java::String &getFloorFlat() const;
    const java::String &getCeilingFlat() const;
    int getLightLevel() const;
    int getSpecial() const;
    int getTag() const;
};

inline DoomSector::DoomSector()
    : floorHeight(), ceilingHeight(), floorFlat(), ceilingFlat(), lightLevel(), special(), tag()
{
}

inline DoomSector::DoomSector(int inFloorHeight, int inCeilingHeight, const java::String &inFloorFlat,
                              const java::String &inCeilingFlat, int inLightLevel, int inSpecial, int inTag)
    : floorHeight(inFloorHeight), ceilingHeight(inCeilingHeight), floorFlat(inFloorFlat), ceilingFlat(inCeilingFlat),
      lightLevel(inLightLevel), special(inSpecial), tag(inTag)
{
}

inline int DoomSector::getFloorHeight() const
{
    return floorHeight;
}

inline int DoomSector::getCeilingHeight() const
{
    return ceilingHeight;
}

inline const java::String &DoomSector::getFloorFlat() const
{
    return floorFlat;
}

inline const java::String &DoomSector::getCeilingFlat() const
{
    return ceilingFlat;
}

inline int DoomSector::getLightLevel() const
{
    return lightLevel;
}

inline int DoomSector::getSpecial() const
{
    return special;
}

inline int DoomSector::getTag() const
{
    return tag;
}

#endif
