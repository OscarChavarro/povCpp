#ifndef __VSDK_DOOM_MAP_STATE__
#define __VSDK_DOOM_MAP_STATE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"

class DoomMap;

/**
The parts of a map of the Doom engine that change while it is played: the
heights of the floors and the ceilings of its sectors (in the fixed point
of the engine), their floor flats and their specials, the specials of its
lines and the textures of its sides.  It starts as the map is.  Each change
of a sector, or of the textures of one of its sides, counts in the version
of the sector, so that what is drawn of it can follow
*/
class DoomMapDynamicState
{
  public:
    // The parts of a side
    static constexpr int UPPER = 0;
    static constexpr int MIDDLE = 1;
    static constexpr int LOWER = 2;

  private:
    java::ArrayList<fixed_t> floors;
    java::ArrayList<fixed_t> ceilings;
    java::ArrayList<java::String> floorFlats;
    java::ArrayList<int> sectorSpecials;
    java::ArrayList<int> versions;
    java::ArrayList<int> lineSpecials;
    // Three per side: upper, middle and lower
    java::ArrayList<java::String> textures;
    java::ArrayList<int> sideSectors;
    void markChanged(int sector);

  public:
    explicit DoomMapDynamicState(const DoomMap &map);
    int getSectorCount() const;
    fixed_t getFloorZ(int sector) const;
    fixed_t getCeilingZ(int sector) const;
    const java::String &getFloorFlat(int sector) const;
    int getSectorSpecial(int sector) const;
    int getVersion(int sector) const;
    int getLineSpecial(int line) const;
    const java::String &getTexture(int side, int part) const;
    void setFloorZ(int sector, fixed_t z);
    void setCeilingZ(int sector, fixed_t z);
    void setFloorFlat(int sector, const java::String &flat);
    void setSectorSpecial(int sector, int special);
    void setLineSpecial(int line, int special);
    void setTexture(int side, int part, const java::String &texture);
};

inline int DoomMapDynamicState::getSectorCount() const
{
    return static_cast<int>(floors.size());
}

inline fixed_t DoomMapDynamicState::getFloorZ(int sector) const
{
    return floors.get(sector);
}

inline fixed_t DoomMapDynamicState::getCeilingZ(int sector) const
{
    return ceilings.get(sector);
}

inline const java::String &DoomMapDynamicState::getFloorFlat(int sector) const
{
    return floorFlats.get(sector);
}

inline int DoomMapDynamicState::getSectorSpecial(int sector) const
{
    return sectorSpecials.get(sector);
}

/**
How many times the sector changed
*/
inline int DoomMapDynamicState::getVersion(int sector) const
{
    return versions.get(sector);
}

inline int DoomMapDynamicState::getLineSpecial(int line) const
{
    return lineSpecials.get(line);
}

inline const java::String &DoomMapDynamicState::getTexture(int side, int part) const
{
    return textures.get(side * 3 + part);
}

inline void DoomMapDynamicState::setSectorSpecial(int sector, int special)
{
    sectorSpecials.set(sector, special);
}

inline void DoomMapDynamicState::setLineSpecial(int line, int special)
{
    lineSpecials.set(line, special);
}

#endif
