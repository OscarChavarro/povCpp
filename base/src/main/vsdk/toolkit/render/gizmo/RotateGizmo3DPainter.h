#ifndef __ROTATE_GIZMO_3D_PAINTER__
#define __ROTATE_GIZMO_3D_PAINTER__

class GizmoPrimitiveSink;
class RotateGizmo;

/**
Builds the world space primitives of a `RotateGizmo` (see
`GizmoPrimitiveSink`), shared by its OpenGL and 2D presentations: the
visible part of its three axis rings and the camera ring (as strips facing
the camera, with the colors the gizmo gives them) and, while a ring is
dragged, the translucent sector of the swept arc.
*/
class RotateGizmo3DPainter {
private:
    RotateGizmo3DPainter();

public:
    /// Opacity of the sector of the swept arc
    static constexpr double ARC_OPACITY = 0.35;

    /**
    @param out receiver of the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    */
    static void paint(GizmoPrimitiveSink* out, const RotateGizmo* gizmo);
};

#endif
