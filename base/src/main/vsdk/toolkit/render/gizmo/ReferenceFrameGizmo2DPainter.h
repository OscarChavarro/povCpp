#ifndef __REFERENCE_FRAME_GIZMO_2D_PAINTER__
#define __REFERENCE_FRAME_GIZMO_2D_PAINTER__

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"

class Gizmo2DDrawList;
class ReferenceFrameGizmo;
class ViewportElementScaler;

/**
Presents a `ReferenceFrameGizmo` as 2D primitives (see
`Gizmo2DDrawList`) at the lower left corner of a viewport: the axes of
`ReferenceFrameGizmo3DPainter`, the same the OpenGL renderers draw, and the
label of each axis, with its color, at its end (which the OpenGL
presentations draw too, see `paintLabels`).
*/
class ReferenceFrameGizmo2DPainter {
private:
    // Size, in pixels, designed for legacy resolutions; a bit smaller than
    // the titles of the viewports
    static const int BASE_LABEL_FONT_SIZE = 12;

    ReferenceFrameGizmo2DPainter();

public:
    /**
    @param gizmo gizmo to present
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @return the matrix that takes the canonical space of the gizmo to the
    clip space of the viewport, so the square `[-1, 1]` in X and Y covers the
    area of the gizmo, at the lower left corner of the viewport
    */
    static Matrix4x4d calculateAreaProjection(const ReferenceFrameGizmo* gizmo,
                                              int viewportWidth,
                                              int viewportHeight);

    /**
    @param out list receiving the primitives
    @param gizmo gizmo to present
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera::getRotation()`
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param scaler sizes of the elements for the resolution of the screen
    */
    static void paint(Gizmo2DDrawList* out, const ReferenceFrameGizmo* gizmo,
                      const Matrix4x4d& cameraRotation, int viewportWidth,
                      int viewportHeight,
                      const ViewportElementScaler* scaler);

    /**
    Adds only the labels of the axes, with their lower left corner at the
    end of each axis.
    @param out list receiving the labels
    @param gizmo gizmo to present
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera::getRotation()`
    @param viewportHeight height of the viewport, in pixels
    @param scaler sizes of the elements for the resolution of the screen
    */
    static void paintLabels(Gizmo2DDrawList* out,
                            const ReferenceFrameGizmo* gizmo,
                            const Matrix4x4d& cameraRotation,
                            int viewportHeight,
                            const ViewportElementScaler* scaler);
};

#endif
