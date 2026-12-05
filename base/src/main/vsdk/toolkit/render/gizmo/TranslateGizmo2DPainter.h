#ifndef __TRANSLATE_GIZMO_2D_PAINTER__
#define __TRANSLATE_GIZMO_2D_PAINTER__

class Camera;
class Gizmo2DDrawList;
class Gizmo2DProjector;
class TranslateGizmo;
class ViewportElementScaler;

/**
Presents a `TranslateGizmo` as 2D primitives (see `Gizmo2DDrawList`): the
primitives of `TranslateGizmo3DPainter`, the same the OpenGL renderers
draw, projected to the pixels of the viewport (see `Gizmo2DProjector`), plus
the labels of the axes next to their tips, which the OpenGL presentations
draw too (see `paintLabels`).
*/
class TranslateGizmo2DPainter {
private:
    TranslateGizmo2DPainter();
    static void paintLabels(Gizmo2DProjector& projector, TranslateGizmo* gizmo,
                            const ViewportElementScaler* scaler);

public:
    /**
    @param out list receiving the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    static void paint(Gizmo2DDrawList* out, TranslateGizmo* gizmo,
                      const Camera* camera,
                      const ViewportElementScaler* scaler);

    /**
    Adds only the labels of the axes, a little beyond the tip of each one
    (yellow when the axis is highlighted), for the presentations that draw
    the gizmo in 3D (see `TranslateGizmo3DPainter`).
    @param out list receiving the labels
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    static void paintLabels(Gizmo2DDrawList* out, TranslateGizmo* gizmo,
                            const Camera* camera,
                            const ViewportElementScaler* scaler);
};

#endif
