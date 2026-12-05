#ifndef __SCALE_GIZMO_3D_PAINTER__
#define __SCALE_GIZMO_3D_PAINTER__

class GizmoPrimitiveSink;
class ScaleGizmo;

/**
Builds the world space primitives of a `ScaleGizmo` (see
`GizmoPrimitiveSink`), shared by its OpenGL and 2D presentations: the
shafts of the axes and the cubes at their tips (solid), the contour of the
flat handles (lines, each half edge with the color the gizmo gives it) and
the translucent interior of the handle selected.
*/
class ScaleGizmo3DPainter {
private:
    ScaleGizmo3DPainter();

public:
    /// Opacity of the interior of the flat handle currently selected
    static constexpr double HANDLE_OPACITY = 0.55;

    /// Depth bias (towards the viewer) of the contour of the flat handles,
    /// so the translucent interior of a selected handle does not z-fight
    /// with its own outline
    static constexpr double CONTOUR_DEPTH_BIAS = -0.0002;

    /**
    @param out receiver of the primitives
    @param gizmo gizmo, with its camera, transformation matrix and scale set
    */
    static void paint(GizmoPrimitiveSink* out, ScaleGizmo* gizmo);
};

#endif
