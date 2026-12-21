#include "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPicker.h"

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"

constexpr double DoomMapVertexPicker::GRAVITY;
constexpr double DoomMapVertexPicker::SAME_PLACE;

DoomMapVertexPicker::DoomMapVertexPicker(
    const java::ArrayList<DoomMapVertexColumn>& inColumns)
    : columns(inColumns), modelVertices()
{
}

void DoomMapVertexPicker::addSurface(const DoomSurface& surface)
{
    const int kind = surface.getKind() == DoomSurface::WALL ?
        DoomMapVertexPick::TEXTURE_VERTEX : DoomMapVertexPick::BSP_VERTEX;
    for ( int i = 0; i < surface.getVertices().size(); i++ ) {
        const Vector3Dd& position = surface.getVertices().get(i);
        if ( !isOfTheMap(position) ) {
            modelVertices.add(DoomMapVertexPick(kind, -1, position));
        }
    }
}

bool DoomMapVertexPicker::isOfTheMap(const Vector3Dd& position) const
{
    for ( int i = 0; i < columns.size(); i++ ) {
        const double dx = columns.get(i).getPosition().x() - position.x();
        const double dy = columns.get(i).getPosition().y() - position.y();
        if ( dx * dx + dy * dy < SAME_PLACE * SAME_PLACE ) {
            return true;
        }
    }
    return false;
}

bool DoomMapVertexPicker::pick(Camera* camera, double x, double y,
                               DoomMapVertexPick* outPick) const
{
    bool picked = false;
    double nearest = GRAVITY * GRAVITY;

    camera->updateVectors();
    for ( int i = 0; i < columns.size(); i++ ) {
        const DoomMapVertexColumn& column = columns.get(i);
        for ( int j = column.getHeightCount() - 1; j >= 0; j-- ) {
            const Vector3Dd position(column.getPosition().x(),
                column.getPosition().y(), column.getHeight(j));
            const double distance = squaredDistance(camera, position, x, y);
            if ( distance < nearest ) {
                nearest = distance;
                *outPick = DoomMapVertexPick(DoomMapVertexPick::MAP_VERTEX,
                    column.getIndex(), position);
                picked = true;
            }
        }
    }
    for ( int i = 0; i < modelVertices.size(); i++ ) {
        const double distance = squaredDistance(camera,
            modelVertices.get(i).getPosition(), x, y);
        if ( distance < nearest ) {
            nearest = distance;
            *outPick = modelVertices.get(i);
            picked = true;
        }
    }
    return picked;
}

double DoomMapVertexPicker::squaredDistance(Camera* camera,
                                            const Vector3Dd& position,
                                            double x, double y)
{
    Vector3Dd pixel;
    if ( !camera->projectPoint(position, &pixel) ) {
        return java::Double::MAX_VALUE;
    }
    return (pixel.x() - x) * (pixel.x() - x) +
        (pixel.y() - y) * (pixel.y() - y);
}
