#ifndef __DOOM_LINE_SIDE_ELEVATION__
#define __DOOM_LINE_SIDE_ELEVATION__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevationPart.h"

class DoomMap;
class DoomMapMedia;
class DoomSurface;
class Vector2Di;

/**
The elevation of a side of a line of a map of the Doom engine (an oriented edge): its wall seen from the front, from
inside its sector. It is a rectangle as long as the line and from the floor to the ceiling of the sector, with the start
of the side at the left, and the parts with the images of the side where DoomMapSurfaces places them: the whole wall of a
line of one side, or the upper, the lower and the masked middle parts of a line of two sides. What no part covers is the
opening to the sector behind.

C++ port of Java's `vsdk.toolkit.environment.scene.doom.DoomLineSideElevation`.
*/
class DoomLineSideElevation
{
  private:
    static constexpr int SIDE_PARTS = 3;

    int lineSide;
    double length;
    double floor;
    double ceiling;
    java::ArrayList<DoomLineSideElevationPart> parts;
    // Of the upper, the middle and the lower part, as the side has them
    java::String textureNames[SIDE_PARTS];

    static double distance(const Vector2Di &start, double x, double y);
    void addPart(const Vector2Di &start, const DoomSurface &quad);

  public:
    /**
    @param line the index of the line in DoomMap::getLines()
    @param side its front side (0) or its back side (1), which the line has
    */
    DoomLineSideElevation(const DoomMap &map, const DoomMapMedia &media, int line, int side);

    /**
    The elevation of a side, by its index in DoomMap::getLineSides(), in the first line that has it, owned by the
    caller; null when none has
    */
    static DoomLineSideElevation *ofLineSide(const DoomMap &map, const DoomMapMedia &media, int lineSide);

    int getLineSide() const;
    double getLength() const;
    double getFloor() const;
    double getCeiling() const;
    double getHeight() const;
    const java::ArrayList<DoomLineSideElevationPart> &getParts() const;

    /**
    The name of the texture of a part of the side, as the side has it: "-" for none
    @param sidePart DoomMapDynamicState::UPPER, MIDDLE or LOWER
    */
    const java::String &getTextureName(int sidePart) const;

    /**
    The height of the middle of what is seen of a part of the side
    @param sidePart DoomMapDynamicState::UPPER, MIDDLE or LOWER
    @return the height in map units, or NaN when nothing of it is seen
    */
    double getCenterOfSidePart(int sidePart) const;
};

/**
The index of the side in DoomMap::getLineSides()
*/
inline int DoomLineSideElevation::getLineSide() const
{
    return lineSide;
}

inline double DoomLineSideElevation::getLength() const
{
    return length;
}

inline double DoomLineSideElevation::getFloor() const
{
    return floor;
}

inline double DoomLineSideElevation::getCeiling() const
{
    return ceiling;
}

/**
The height of the sector, 0 for a closed door
*/
inline double DoomLineSideElevation::getHeight() const
{
    return ceiling > floor ? ceiling - floor : 0.0;
}

inline const java::ArrayList<DoomLineSideElevationPart> &DoomLineSideElevation::getParts() const
{
    return parts;
}

inline const java::String &DoomLineSideElevation::getTextureName(int sidePart) const
{
    return textureNames[sidePart];
}

#endif
