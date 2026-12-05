#ifndef __CAMERA_CONTROL_GIZMO_3D_PAINTER__
#define __CAMERA_CONTROL_GIZMO_3D_PAINTER__

#include "vsdk/toolkit/environment/material/RendererConfiguration.h"

class CameraControlGizmo;
class GizmoPrimitiveSink;

/**
Presentation decisions of a `CameraControlGizmo` (a ViewCube) for the
renderers that draw it in 3D, with a depth buffer of its own over its HUD
area: its parts are lit surfaces (see `createPartsQuality`), and the edges of
their boundary representations are lines slightly towards the viewer (see
`paintEdges`), so the surfaces hide the edges behind them but not their own.
Its labels are the ones of `CameraControlGizmo2DPainter::paintLabels`.
*/
class CameraControlGizmo3DPainter {
private:
    CameraControlGizmo3DPainter();

public:
    /// Depth bias (towards the viewer) of the edges, so they are not hidden
    /// by the faces they belong to
    static constexpr double EDGE_DEPTH_BIAS = -0.0005;

    /**
    @return the configuration the parts of the gizmo are drawn with:
    Gouraud shaded surfaces, without wires, textures nor normals
    */
    static RendererConfiguration createPartsQuality();

    /**
    Adds the edges of the parts of the gizmo (see
    `CameraControlGizmo::getEdgeSegments`), in the space of its HUD camera,
    with its line color.
    @param out receiver of the primitives
    @param gizmo gizmo to present
    @param lineWidth width of the edges, in pixels
    */
    static void paintEdges(GizmoPrimitiveSink* out, CameraControlGizmo* gizmo,
                           double lineWidth);
};

#endif
