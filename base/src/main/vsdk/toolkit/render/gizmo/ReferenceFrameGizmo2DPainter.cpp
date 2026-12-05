#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DProjector.h"
#include "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo3DPainter.h"

ReferenceFrameGizmo2DPainter::ReferenceFrameGizmo2DPainter()
{
}

Matrix4x4d ReferenceFrameGizmo2DPainter::calculateAreaProjection(
    const ReferenceFrameGizmo* gizmo, int viewportWidth, int viewportHeight)
{
    double sx = (double)gizmo->getSizeInPixels() / viewportWidth;
    double sy = (double)gizmo->getSizeInPixels() / viewportHeight;

    return Matrix4x4d::identityMatrix()
        .withVal(0, 0, sx).withVal(0, 3, sx - 1.0)
        .withVal(1, 1, sy).withVal(1, 3, sy - 1.0);
}

void ReferenceFrameGizmo2DPainter::paint(Gizmo2DDrawList* out,
    const ReferenceFrameGizmo* gizmo, const Matrix4x4d& cameraRotation,
    int viewportWidth, int viewportHeight,
    const ViewportElementScaler* scaler)
{
    if ( out == nullptr || gizmo == nullptr ) {
        return;
    }
    Gizmo2DProjector projector(
        calculateAreaProjection(gizmo, viewportWidth, viewportHeight),
        viewportWidth, viewportHeight, out);

    ReferenceFrameGizmo3DPainter::paint(&projector, gizmo, cameraRotation);
    paintLabels(out, gizmo, cameraRotation, viewportHeight, scaler);
}

void ReferenceFrameGizmo2DPainter::paintLabels(Gizmo2DDrawList* out,
    const ReferenceFrameGizmo* gizmo, const Matrix4x4d& cameraRotation,
    int viewportHeight, const ViewportElementScaler* scaler)
{
    if ( out == nullptr || gizmo == nullptr || !gizmo->isVisible() ) {
        return;
    }
    Matrix4x4d orientation = gizmo->estimateOrientation(cameraRotation);
    int size = gizmo->getSizeInPixels();
    int fontSize = scaler->scaleSize(BASE_LABEL_FONT_SIZE);

    for ( int axis = 0; axis < ReferenceFrameGizmo::NUMBER_OF_AXES; axis++ ) {
        Vector3Dd p = orientation.multiply(gizmo->getLabelPosition(axis));
        // Canonical space [-1, 1] covers the area of the gizmo
        out->addOverlayLabel((p.x() + 1) * size / 2,
            viewportHeight - (p.y() + 1) * size / 2,
            gizmo->getAxisLabel(axis), gizmo->getAxisColor(axis), fontSize,
            Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}
