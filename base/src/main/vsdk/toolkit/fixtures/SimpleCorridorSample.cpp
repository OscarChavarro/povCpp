#include "vsdk/toolkit/fixtures/SimpleCorridorSample.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb SimpleCorridorSample::FLOOR_COLOR(0.5, 0.5, 0.9);
const ColorRgb SimpleCorridorSample::CEILING_COLOR(0.0, 0.0, 1.0);
const ColorRgb SimpleCorridorSample::END_WALL_COLORS[4] = {
    ColorRgb(0.9, 0.5, 0.5),
    ColorRgb(0.5, 0.9, 0.5),
    ColorRgb(1.0, 0.0, 0.0),
    ColorRgb(0.0, 1.0, 0.0)
};
const ColorRgb SimpleCorridorSample::SIDE_WALL_COLOR(0.9, 0.5, 0.8);
constexpr double SimpleCorridorSample::ROOM_FLOOR_OFFSET;
constexpr double SimpleCorridorSample::CORRIDOR_FLOOR_OFFSET;

SimpleCorridorSample::SimpleCorridorSample()
    : width(6), widthTiles(6), length(20), lengthTiles(20), height(4),
      heightTiles(4), interSpace(0.05)
{
}

double SimpleCorridorSample::getWidth() const
{
    return width;
}

int SimpleCorridorSample::getWidthTiles() const
{
    return widthTiles;
}

double SimpleCorridorSample::getLength() const
{
    return length;
}

int SimpleCorridorSample::getLengthTiles() const
{
    return lengthTiles;
}

double SimpleCorridorSample::getHeight() const
{
    return height;
}

int SimpleCorridorSample::getHeightTiles() const
{
    return heightTiles;
}

double SimpleCorridorSample::getInterSpace() const
{
    return interSpace;
}

void SimpleCorridorSample::paint(GizmoPrimitiveSink* out) const
{
    if ( out == nullptr ) {
        return;
    }
    java::ArrayList<Vector3Dd> t;

    addTilesCenter(t, 0, false, 0);
    flush(out, t, FLOOR_COLOR);
    for ( int i = 0; i < 4; i++ ) {
        addTilesLong(t, 90 * i, false, 0);
        flush(out, t, FLOOR_COLOR);
    }

    addTilesCenter(t, 0, true, height);
    flush(out, t, CEILING_COLOR);
    for ( int i = 0; i < 4; i++ ) {
        addTilesLong(t, 90 * i, true, height);
        flush(out, t, CEILING_COLOR);
    }

    for ( int i = 0; i < 4; i++ ) {
        addTilesWallA(t, 90 * i);
        flush(out, t, END_WALL_COLORS[i]);
    }

    for ( int i = 0; i < 4; i++ ) {
        addTilesWallB(t, 90 * i);
        flush(out, t, SIDE_WALL_COLOR);
        addTilesWallC(t, 90 * i);
        flush(out, t, SIDE_WALL_COLOR);
    }
}

void SimpleCorridorSample::flush(GizmoPrimitiveSink* out,
                                 java::ArrayList<Vector3Dd>& t,
                                 const ColorRgb& color)
{
    out->addTriangles(t, color, 1.0);
    t.clear();
}

void SimpleCorridorSample::addTilesCenter(java::ArrayList<Vector3Dd>& t,
    double rotZDeg, bool flipYZ, double translateZ) const
{
    double da = width / ((double)widthTiles);
    double e = ROOM_FLOOR_OFFSET;
    double s = interSpace / 2;

    for ( int i = 0; i < widthTiles; i++ ) {
        double x = -width/2 + i * da;
        for ( int j = 0; j < widthTiles; j++ ) {
            double y = -width/2 + j * da;
            addQuad(t,
                x + s, y + s, -e,
                x + da - s, y + s, -e,
                x + da - s, y + da - s, -e,
                x + s, y + da - s, -e,
                rotZDeg, flipYZ, translateZ);
        }
    }
}

void SimpleCorridorSample::addTilesLong(java::ArrayList<Vector3Dd>& t,
    double rotZDeg, bool flipYZ, double translateZ) const
{
    double da = width / ((double)widthTiles);
    double db = length / ((double)lengthTiles);
    double e = CORRIDOR_FLOOR_OFFSET;
    double s = interSpace / 2;

    for ( int i = 0; i < lengthTiles; i++ ) {
        double x = -width/2 - length + i * db;
        for ( int j = 0; j < widthTiles; j++ ) {
            double y = -width/2 + j * da;
            addQuad(t,
                x + s, y + s, -e,
                x + da - s, y + s, -e,
                x + da - s, y + da - s, -e,
                x + s, y + da - s, -e,
                rotZDeg, flipYZ, translateZ);
        }
    }
}

void SimpleCorridorSample::addTilesWallA(java::ArrayList<Vector3Dd>& t,
                                         double rotZDeg) const
{
    double da = width / ((double)widthTiles);
    double dc = height / ((double)heightTiles);
    double s = interSpace / 2;
    double x = -width/2 - length;

    for ( int i = 0; i < heightTiles; i++ ) {
        double z = i * dc;
        for ( int j = 0; j < widthTiles; j++ ) {
            double y = -width/2 + j * da;
            addQuad(t,
                x, y + s, z + dc - s,
                x, y + s, z + s,
                x, y + da - s, z + s,
                x, y + da - s, z + dc - s,
                rotZDeg, false, 0);
        }
    }
}

void SimpleCorridorSample::addTilesWallB(java::ArrayList<Vector3Dd>& t,
                                         double rotZDeg) const
{
    double db = length / ((double)lengthTiles);
    double dc = height / ((double)heightTiles);
    double s = interSpace / 2;
    double x = -width/2;

    for ( int i = 0; i < heightTiles; i++ ) {
        double z = i * dc;
        for ( int j = 0; j < lengthTiles; j++ ) {
            double y = width/2 + j * db;
            addQuad(t,
                x, y + s, z + dc - s,
                x, y + s, z + s,
                x, y + db - s, z + s,
                x, y + db - s, z + dc - s,
                rotZDeg, false, 0);
        }
    }
}

void SimpleCorridorSample::addTilesWallC(java::ArrayList<Vector3Dd>& t,
                                         double rotZDeg) const
{
    double db = length / ((double)lengthTiles);
    double dc = height / ((double)heightTiles);
    double s = interSpace / 2;
    double y = width/2;

    for ( int i = 0; i < lengthTiles; i++ ) {
        double x = -width/2 - length + i * db;
        for ( int j = 0; j < heightTiles; j++ ) {
            double z = j * dc;
            addQuad(t,
                x + s, y, z + s,
                x + db - s, y, z + s,
                x + db - s, y, z + dc - s,
                x + s, y, z + dc - s,
                rotZDeg, false, 0);
        }
    }
}

/**
Adds a quad as the triangles (1, 2, 3) and (1, 3, 4).
*/
void SimpleCorridorSample::addQuad(java::ArrayList<Vector3Dd>& t,
    double x1, double y1, double z1,
    double x2, double y2, double z2,
    double x3, double y3, double z3,
    double x4, double y4, double z4,
    double rotZDeg, bool flipYZ, double translateZ)
{
    Vector3Dd p1 = place(x1, y1, z1, rotZDeg, flipYZ, translateZ);
    Vector3Dd p2 = place(x2, y2, z2, rotZDeg, flipYZ, translateZ);
    Vector3Dd p3 = place(x3, y3, z3, rotZDeg, flipYZ, translateZ);
    Vector3Dd p4 = place(x4, y4, z4, rotZDeg, flipYZ, translateZ);

    t.add(p1);
    t.add(p2);
    t.add(p3);
    t.add(p1);
    t.add(p3);
    t.add(p4);
}

/**
@return the point turned 180 degrees around x (if flipYZ), then rotZDeg
degrees around z, then raised translateZ along z
*/
Vector3Dd SimpleCorridorSample::place(double x, double y, double z,
                                      double rotZDeg, bool flipYZ,
                                      double translateZ)
{
    double ty = flipYZ ? -y : y;
    double tz = flipYZ ? -z : z;
    double angle = java::Math::toRadians(rotZDeg);
    double cos = java::Math::cos(angle);
    double sin = java::Math::sin(angle);

    return Vector3Dd(x * cos - ty * sin, x * sin + ty * cos, tz + translateZ);
}
