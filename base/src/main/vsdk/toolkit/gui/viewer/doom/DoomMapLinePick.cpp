#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePick.h"

constexpr int DoomMapLinePick::MAP_LINE;
constexpr int DoomMapLinePick::BSP_EDGE;
constexpr int DoomMapLinePick::TRIANGULATION_EDGE;

DoomMapLinePick::DoomMapLinePick()
    : kind(MAP_LINE), line(-1), side(-1), position()
{
}

DoomMapLinePick::DoomMapLinePick(int inKind, int inLine, int inSide,
                                 const Vector3Dd& inPosition)
    : kind(inKind), line(inLine), side(inSide), position(inPosition)
{
}

int DoomMapLinePick::getKind() const
{
    return kind;
}

int DoomMapLinePick::getLine() const
{
    return line;
}

int DoomMapLinePick::getSide() const
{
    return side;
}

const Vector3Dd& DoomMapLinePick::getPosition() const
{
    return position;
}

java::String DoomMapLinePick::getNote(const java::String& array) const
{
    if ( kind == BSP_EDGE ) {
        return java::String("BSP only, not in ") + array + "[]";
    }
    if ( kind == TRIANGULATION_EDGE ) {
        return java::String("Triangulation only, not in ") + array + "[]";
    }
    return java::String();
}
