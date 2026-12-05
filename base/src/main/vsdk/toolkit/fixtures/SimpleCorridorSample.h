#ifndef __SIMPLE_CORRIDOR_SAMPLE__
#define __SIMPLE_CORRIDOR_SAMPLE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class GizmoPrimitiveSink;

/**
Geometry of a sample scene used by the examples: a cross of four corridors
(along +x, +y, -x and -y) around a square room centered at the origin, with
a floor at z = 0 and a ceiling at z = `getHeight()`, all of them made of
square tiles separated by `getInterSpace()`. The tiles face the inside of
the corridors (they are meant to be drawn with back face culling).

`paint` adds the tiles as opaque triangles, in groups of the same color:

- The floor (`FLOOR_COLOR`): the room, then the four corridors.
- The ceiling (`CEILING_COLOR`): the room, then the four corridors.
- The walls at the end of the corridors (`END_WALL_COLORS`, one per
  corridor).
- For each corridor, its two side walls (`SIDE_WALL_COLOR`).

The corridors are copies of the one along -x, turned 0, 90, 180 and 270
degrees around z; the ceiling is the floor turned 180 degrees around x and
raised to the height of the corridor.

The OpenGL adapters (`OpenGL1SimpleCorridorSample`,
`OpenGL4SimpleCorridorSample`) only draw these triangles.

C++ counterpart of Java's `vsdk.toolkit.fixtures.SimpleCorridorSample`.
*/
class SimpleCorridorSample {
public:
    static const ColorRgb FLOOR_COLOR;
    static const ColorRgb CEILING_COLOR;
    static const ColorRgb END_WALL_COLORS[4];
    static const ColorRgb SIDE_WALL_COLOR;
    /// Distance under the floor of the tiles of the room
    static constexpr double ROOM_FLOOR_OFFSET = 0.005;
    /// Distance under the floor of the tiles of the corridors
    static constexpr double CORRIDOR_FLOOR_OFFSET = 0.001;

    /**
    A corridor 6 wide (6 tiles), 20 long (20 tiles) and 4 high (4 tiles),
    with 0.05 between tiles.
    */
    SimpleCorridorSample();

    double getWidth() const;
    int getWidthTiles() const;
    double getLength() const;
    int getLengthTiles() const;
    double getHeight() const;
    int getHeightTiles() const;
    double getInterSpace() const;

    /**
    Adds the tiles, as triangles, in the order of the class description.
    @param out sink receiving the triangles
    */
    void paint(GizmoPrimitiveSink* out) const;

private:
    double width;
    int widthTiles;
    double length;
    int lengthTiles;
    double height;
    int heightTiles;
    double interSpace;

    static void flush(GizmoPrimitiveSink* out, java::ArrayList<Vector3Dd>& t,
                      const ColorRgb& color);
    void addTilesCenter(java::ArrayList<Vector3Dd>& t, double rotZDeg,
                        bool flipYZ, double translateZ) const;
    void addTilesLong(java::ArrayList<Vector3Dd>& t, double rotZDeg,
                      bool flipYZ, double translateZ) const;
    void addTilesWallA(java::ArrayList<Vector3Dd>& t, double rotZDeg) const;
    void addTilesWallB(java::ArrayList<Vector3Dd>& t, double rotZDeg) const;
    void addTilesWallC(java::ArrayList<Vector3Dd>& t, double rotZDeg) const;
    static void addQuad(java::ArrayList<Vector3Dd>& t,
        double x1, double y1, double z1,
        double x2, double y2, double z2,
        double x3, double y3, double z3,
        double x4, double y4, double z4,
        double rotZDeg, bool flipYZ, double translateZ);
    static Vector3Dd place(double x, double y, double z, double rotZDeg,
                           bool flipYZ, double translateZ);
};

#endif
