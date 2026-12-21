#include "vsdk/toolkit/media/doom/DoomColorMaps.h"

constexpr int DoomColorMaps::COLORS;

DoomColorMaps::DoomColorMaps(const java::ArrayList<unsigned char> &inIndexes)
    : maps()
{
    java::ArrayList<unsigned char> map;
    for (int i = 0; i + COLORS <= inIndexes.size(); i += COLORS)
    {
        map.clear();
        for (int color = 0; color < COLORS; color++)
        {
            map.add(inIndexes.get(i + color));
        }
        maps.add(DoomColorMap(map));
    }
}
