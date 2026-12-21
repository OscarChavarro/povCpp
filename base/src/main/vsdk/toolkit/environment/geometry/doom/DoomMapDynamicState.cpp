#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"

constexpr int DoomMapDynamicState::UPPER;
constexpr int DoomMapDynamicState::MIDDLE;
constexpr int DoomMapDynamicState::LOWER;

DoomMapDynamicState::DoomMapDynamicState(const DoomMap &map)
    : floors(), ceilings(), floorFlats(), sectorSpecials(), versions(), lineSpecials(), textures(), sideSectors()
{
    for (long int i = 0; i < map.getSectors().size(); i++)
    {
        const DoomSector &sector = map.getSectors().get(i);
        floors.add(sector.getFloorHeight() << FixedPointDefs::FRACBITS);
        ceilings.add(sector.getCeilingHeight() << FixedPointDefs::FRACBITS);
        floorFlats.add(sector.getFloorFlat());
        sectorSpecials.add(sector.getSpecial());
        versions.add(0);
    }
    for (long int i = 0; i < map.getLines().size(); i++)
    {
        lineSpecials.add(map.getLines().get(i).getSpecial());
    }
    for (long int i = 0; i < map.getLineSides().size(); i++)
    {
        const DoomLineSide &side = map.getLineSides().get(i);
        textures.add(side.getUpperTexture());
        textures.add(side.getMiddleTexture());
        textures.add(side.getLowerTexture());
        sideSectors.add(side.getSector());
    }
}

void DoomMapDynamicState::markChanged(int sector)
{
    if (sector >= 0 && sector < versions.size())
    {
        versions.set(sector, versions.get(sector) + 1);
    }
}

void DoomMapDynamicState::setFloorZ(int sector, fixed_t z)
{
    if (floors.get(sector) != z)
    {
        floors.set(sector, z);
        markChanged(sector);
    }
}

void DoomMapDynamicState::setCeilingZ(int sector, fixed_t z)
{
    if (ceilings.get(sector) != z)
    {
        ceilings.set(sector, z);
        markChanged(sector);
    }
}

void DoomMapDynamicState::setFloorFlat(int sector, const java::String &flat)
{
    if (!floorFlats.get(sector).equals(flat))
    {
        floorFlats.set(sector, flat);
        markChanged(sector);
    }
}

void DoomMapDynamicState::setTexture(int side, int part, const java::String &texture)
{
    if (!textures.get(side * 3 + part).equals(texture))
    {
        textures.set(side * 3 + part, texture);
        markChanged(sideSectors.get(side));
    }
}
