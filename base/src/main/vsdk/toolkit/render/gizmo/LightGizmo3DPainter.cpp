#include "vsdk/toolkit/render/gizmo/LightGizmo3DPainter.h"

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/gui/gizmo/LightGizmoOmniBillboard.h"
#include "vsdk/toolkit/media/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb LightGizmo3DPainter::SELECTED_COLOR(1, 1, 0);
constexpr double LightGizmo3DPainter::LINE_WIDTH;
constexpr double LightGizmo3DPainter::SELECTED_LINE_WIDTH;

void LightGizmo3DPainter::paint(GizmoPrimitiveSink* out, const Light* light,
                                const Camera* camera, LightGizmoStyle style,
                                bool selected, int viewportWidth,
                                int viewportHeight, double scale)
{
    if ( out == nullptr || light == nullptr ) {
        return;
    }
    Vector3Dd p = light->getPosition();
    ColorRgb c = selected ? SELECTED_COLOR : light->getEmission();
    double w = selected ? SELECTED_LINE_WIDTH : LINE_WIDTH;
    double halfSize = LightGizmoOmniBillboard::calculateWorldHalfSize(
        camera, p, viewportWidth, viewportHeight) * scale;

    if ( style == LightGizmoStyle::OMNI_BILLBOARD && camera != nullptr ) {
        paintBillboard(out, p, camera, 2.0 * halfSize, c, w);
        return;
    }
    paintCross(out, p, halfSize, c, w);
}

void LightGizmo3DPainter::paintCross(GizmoPrimitiveSink* out,
                                     const Vector3Dd& p, double d,
                                     const ColorRgb& c, double w)
{
    out->addSegment(Vector3Dd(p.x() - d, p.y(), p.z()),
        Vector3Dd(p.x() + d, p.y(), p.z()), c, w, 0.0);
    out->addSegment(Vector3Dd(p.x(), p.y() - d, p.z()),
        Vector3Dd(p.x(), p.y() + d, p.z()), c, w, 0.0);
    out->addSegment(Vector3Dd(p.x(), p.y(), p.z() - d),
        Vector3Dd(p.x(), p.y(), p.z() + d), c, w, 0.0);
}

void LightGizmo3DPainter::paintBillboard(GizmoPrimitiveSink* out,
                                         const Vector3Dd& center,
                                         const Camera* camera,
                                         double worldSize, const ColorRgb& c,
                                         double w)
{
    Vector3Dd right = camera->getLeft().multiply(-1.0).normalized();
    Vector3Dd up = camera->getUp().normalized();
    Calligraphic2DBuffer pattern = LightGizmoOmniBillboard::createLinePattern();

    for ( int i = 0; i < pattern.getNumLines(); i++ ) {
        Vector3Dd* p0 = pattern.get2DLinePoint0(i);
        Vector3Dd* p1 = pattern.get2DLinePoint1(i);

        if ( p0 != nullptr && p1 != nullptr ) {
            out->addSegment(
                mapPatternPointToWorld(*p0, center, right, up, worldSize),
                mapPatternPointToWorld(*p1, center, right, up, worldSize),
                c, w, 0.0);
        }
        delete p0;
        delete p1;
    }
}

/**
@return the point of the pattern (in [0, 1] x [0, 1], centered at
(0.5, 0.5)) on the plane through the center spanned by right and up
*/
Vector3Dd LightGizmo3DPainter::mapPatternPointToWorld(
    const Vector3Dd& point, const Vector3Dd& center, const Vector3Dd& right,
    const Vector3Dd& up, double worldSize)
{
    double localX = (point.x() - 0.5) * worldSize;
    double localY = (point.y() - 0.5) * worldSize;

    return center.add(right.multiply(localX)).add(up.multiply(localY));
}
