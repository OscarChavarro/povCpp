#ifndef __LIGHT_GIZMO_3D_PAINTER__
#define __LIGHT_GIZMO_3D_PAINTER__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/gizmo/LightGizmoStyle.h"

class Camera;
class GizmoPrimitiveSink;
class Light;

/**
Presentation of the gizmo of a light, shared by every adapter that draws it,
as segments in world coordinates, of the emission color of the light (or
`SELECTED_COLOR`, wider, when it is selected), with a constant apparent size
in the viewport (see `LightGizmoOmniBillboard::calculateWorldHalfSize`):

- `LightGizmoStyle::CROSS`: three segments along the axes, centered at the
  light.
- `LightGizmoStyle::OMNI_BILLBOARD`: the pattern of
  `LightGizmoOmniBillboard::createLinePattern`, centered at the light and
  facing the camera; without a camera, the cross.

C++ counterpart of Java's `vsdk.toolkit.render.gizmo.LightGizmo3DPainter`.
*/
class LightGizmo3DPainter {
public:
    static const ColorRgb SELECTED_COLOR;
    static constexpr double LINE_WIDTH = 2.0;
    static constexpr double SELECTED_LINE_WIDTH = 4.0;

    /**
    @param out sink receiving the segments
    @param light the light
    @param camera camera that views the light, or null
    @param style shape of the gizmo
    @param selected true if the light is selected
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param scale factor applied to the size of the gizmo
    */
    static void paint(GizmoPrimitiveSink* out, const Light* light,
                      const Camera* camera, LightGizmoStyle style,
                      bool selected, int viewportWidth, int viewportHeight,
                      double scale);

    /**
    Adds three segments along the axes, centered at p.
    @param out sink receiving the segments
    @param p center of the cross
    @param d half size of the cross
    @param c color of the segments
    @param w width of the segments, in pixels
    */
    static void paintCross(GizmoPrimitiveSink* out, const Vector3Dd& p,
                           double d, const ColorRgb& c, double w);

private:
    LightGizmo3DPainter();

    static void paintBillboard(GizmoPrimitiveSink* out,
                               const Vector3Dd& center, const Camera* camera,
                               double worldSize, const ColorRgb& c, double w);
    static Vector3Dd mapPatternPointToWorld(const Vector3Dd& point,
                                            const Vector3Dd& center,
                                            const Vector3Dd& right,
                                            const Vector3Dd& up,
                                            double worldSize);
};

#endif
