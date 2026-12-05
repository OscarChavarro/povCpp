#ifndef __ROTATE_GIZMO_2D_PAINTER__
#define __ROTATE_GIZMO_2D_PAINTER__

class Camera;
class Gizmo2DDrawList;
class Gizmo2DProjector;
class RotateGizmo;
class ViewportElementScaler;

/**
Presents a `RotateGizmo` as 2D primitives (see `Gizmo2DDrawList`): the
primitives of `RotateGizmo3DPainter`, the same the OpenGL renderers draw,
projected to the pixels of the viewport (see `Gizmo2DProjector`), plus the
label with the angle of the swept arc, which the OpenGL presentations draw
too (see `paintArcLabel`).
*/
class RotateGizmo2DPainter {
private:
    RotateGizmo2DPainter();
    static void paintArcLabel(Gizmo2DProjector& projector,
                              const RotateGizmo* gizmo,
                              const ViewportElementScaler* scaler);

public:
    /**
    @param out list receiving the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    static void paint(Gizmo2DDrawList* out, const RotateGizmo* gizmo,
                      const Camera* camera,
                      const ViewportElementScaler* scaler);

    /**
    Adds only the label with the angle of the swept arc (if the gizmo shows
    one), centered at the middle of the arc and with its color, for the
    presentations that draw the gizmo in 3D (see `RotateGizmo3DPainter`).
    @param out list receiving the label
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    static void paintArcLabel(Gizmo2DDrawList* out, const RotateGizmo* gizmo,
                              const Camera* camera,
                              const ViewportElementScaler* scaler);
};

#endif
