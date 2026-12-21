#include "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPick.h"

constexpr int DoomMapVertexPick::MAP_VERTEX;
constexpr int DoomMapVertexPick::BSP_VERTEX;
constexpr int DoomMapVertexPick::TEXTURE_VERTEX;

DoomMapVertexPick::DoomMapVertexPick()
    : kind(MAP_VERTEX), vertex(-1), position()
{
}

DoomMapVertexPick::DoomMapVertexPick(int inKind, int inVertex,
                                     const Vector3Dd& inPosition)
    : kind(inKind), vertex(inVertex), position(inPosition)
{
}

int DoomMapVertexPick::getKind() const
{
    return kind;
}

int DoomMapVertexPick::getVertex() const
{
    return vertex;
}

const Vector3Dd& DoomMapVertexPick::getPosition() const
{
    return position;
}

java::String DoomMapVertexPick::getNote() const
{
    if ( kind == BSP_VERTEX ) {
        return java::String("BSP only, not in vertices[]");
    }
    if ( kind == TEXTURE_VERTEX ) {
        return java::String("Texture only, not in vertices[]");
    }
    return java::String();
}
