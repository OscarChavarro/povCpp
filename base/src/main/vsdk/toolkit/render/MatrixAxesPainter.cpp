#include "vsdk/toolkit/render/MatrixAxesPainter.h"

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb MatrixAxesPainter::X_COLOR(1, 0, 0);
const ColorRgb MatrixAxesPainter::Y_COLOR(0, 1, 0);
const ColorRgb MatrixAxesPainter::Z_COLOR(0, 0, 1);

void MatrixAxesPainter::paint(GizmoPrimitiveSink* out, const Matrix4x4d& a)
{
    if ( out == nullptr ) {
        return;
    }
    Vector3Dd origin(a.get(0, 3), a.get(1, 3), a.get(2, 3));

    addAxis(out, a, origin, 0, X_COLOR);
    addAxis(out, a, origin, 1, Y_COLOR);
    addAxis(out, a, origin, 2, Z_COLOR);
}

void MatrixAxesPainter::addAxis(GizmoPrimitiveSink* out, const Matrix4x4d& a,
                                const Vector3Dd& origin, int column,
                                const ColorRgb& color)
{
    Vector3Dd end(origin.x() + a.get(0, column),
        origin.y() + a.get(1, column), origin.z() + a.get(2, column));

    out->addSegment(origin, end, color, 1.0, 0.0);
}
