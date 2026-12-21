#ifndef __VSDK_DOOM_SURFACE__
#define __VSDK_DOOM_SURFACE__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

/**
A convex polygon of a map of the Doom engine, as the engine shows it: a
floor, a ceiling or a part of a wall, its image (the name of a flat or of a
wall texture; empty for a part of a wall whose texture is missing), the
light level it is drawn with, and its vertices, counterclockwise seen from
the side the player sees it from, with the texel of the image at each one.

Texels are (column, row) of the image, rows from the top, and repeat with
the size of the image. Those of a scrolling surface move: at each tic the
image is one column further, so that it goes to the left.
*/
class DoomSurface
{
  public:
    static constexpr int FLOOR = 0;
    static constexpr int CEILING = 1;
    static constexpr int WALL = 2;
    static constexpr int NO_SIDE_PART = -1;

  private:
    int kind;
    java::String image;
    int lightLevel;
    java::ArrayList<Vector3Dd> vertices;
    java::ArrayList<Vector2Dd> texels;
    bool scrolling;
    int sidePart;

  public:
    // Only used by ArrayList
    DoomSurface();
    DoomSurface(int inKind, const java::String &inImage, int inLightLevel, const java::ArrayList<Vector3Dd> &inVertices,
                const java::ArrayList<Vector2Dd> &inTexels);
    DoomSurface(int inKind, const java::String &inImage, int inLightLevel, const java::ArrayList<Vector3Dd> &inVertices,
                const java::ArrayList<Vector2Dd> &inTexels, bool inScrolling, int inSidePart);

    int getKind() const;
    bool isFlat() const;
    const java::String &getImage() const;
    int getLightLevel() const;
    const java::ArrayList<Vector3Dd> &getVertices() const;
    const java::ArrayList<Vector2Dd> &getTexels() const;
    bool isScrolling() const;
    int getSidePart() const;
};

inline DoomSurface::DoomSurface()
    : kind(FLOOR), image(), lightLevel(0), vertices(), texels(), scrolling(false), sidePart(NO_SIDE_PART)
{
}

/**
vertices and texels have the same size
*/
inline DoomSurface::DoomSurface(int inKind, const java::String &inImage, int inLightLevel,
                                const java::ArrayList<Vector3Dd> &inVertices,
                                const java::ArrayList<Vector2Dd> &inTexels)
    : kind(inKind), image(inImage), lightLevel(inLightLevel), vertices(inVertices), texels(inTexels),
      scrolling(false), sidePart(NO_SIDE_PART)
{
}

/**
The same, for a wall: whether its image scrolls, and the part of its side that it is
*/
inline DoomSurface::DoomSurface(int inKind, const java::String &inImage, int inLightLevel,
                                const java::ArrayList<Vector3Dd> &inVertices,
                                const java::ArrayList<Vector2Dd> &inTexels, bool inScrolling, int inSidePart)
    : kind(inKind), image(inImage), lightLevel(inLightLevel), vertices(inVertices), texels(inTexels),
      scrolling(inScrolling), sidePart(inSidePart)
{
}

inline int DoomSurface::getKind() const
{
    return kind;
}

/**
Whether its image is a flat (floors and ceilings) or a wall texture
*/
inline bool DoomSurface::isFlat() const
{
    return kind != WALL;
}

inline const java::String &DoomSurface::getImage() const
{
    return image;
}

inline int DoomSurface::getLightLevel() const
{
    return lightLevel;
}

inline const java::ArrayList<Vector3Dd> &DoomSurface::getVertices() const
{
    return vertices;
}

inline const java::ArrayList<Vector2Dd> &DoomSurface::getTexels() const
{
    return texels;
}

inline bool DoomSurface::isScrolling() const
{
    return scrolling;
}

/**
The part of its side that a wall is (DoomMapDynamicState::UPPER, MIDDLE or LOWER), or NO_SIDE_PART
*/
inline int DoomSurface::getSidePart() const
{
    return sidePart;
}

#endif
