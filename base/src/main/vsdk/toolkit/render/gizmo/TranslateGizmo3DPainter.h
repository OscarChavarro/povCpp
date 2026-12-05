#ifndef __TRANSLATE_GIZMO_3D_PAINTER__
#define __TRANSLATE_GIZMO_3D_PAINTER__

class Cone;
class GizmoPrimitiveSink;
class SimpleBody;
class TranslateGizmo;

/**
Builds the world space primitives of a `TranslateGizmo` (see
`GizmoPrimitiveSink`), shared by its OpenGL and 2D presentations:

- The lines of the axes and of the plane handles, as triangle strips facing
  the camera, so they have the width given by `TranslateGizmo::getLineWidth`.
- The heads of the axes, as cones (see `GizmoSolidTessellator`) with a
  darker base.
- The plane handle selected, as a translucent quad.
*/
class TranslateGizmo3DPainter {
private:
    TranslateGizmo3DPainter();

    /**
    A cone whose base is at the position of the element, pointing to the
    local +Z direction of the element: its side and its darker base.
    */
    static void addCone(GizmoPrimitiveSink* out, const SimpleBody* element,
                        const Cone* cone);

public:
    /// Factor of the color of a cone that gives the color of its base
    static constexpr double CONE_BASE_SHADE = 0.5;

    /**
    @param out receiver of the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    */
    static void paint(GizmoPrimitiveSink* out, TranslateGizmo* gizmo);
};

#endif
