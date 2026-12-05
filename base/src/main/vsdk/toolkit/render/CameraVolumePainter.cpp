#include "vsdk/toolkit/render/CameraVolumePainter.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb CameraVolumePainter::ORIGIN_COLOR(1.0, 0.5, 0.5);
const ColorRgb CameraVolumePainter::FRUSTUM_COLOR(0.0, 1.0, 1.0);
constexpr double CameraVolumePainter::ORIGIN_LINE_WIDTH;
constexpr double CameraVolumePainter::FRUSTUM_LINE_WIDTH;
constexpr double CameraVolumePainter::ORIGIN_SIZE;

void CameraVolumePainter::paint(GizmoPrimitiveSink* out, const Camera* cam)
{
    if ( out == nullptr || cam == nullptr ) {
        return;
    }
    double npd = cam->getNearPlaneDistance();
    double fpd = cam->getFarPlaneDistance();
    double xn;
    double yn;
    double xf;
    double yf;

    if ( cam->getProjectionMode() != Camera::PROJECTION_MODE_ORTHOGONAL ) {
        yn = 2 * npd * java::Math::tan(java::Math::toRadians(cam->getFov()) / 2);
        xn = yn * (cam->getViewportXSize() / cam->getViewportYSize());
    }
    else {
        if ( cam->getViewportXSize() > cam->getViewportYSize() ) {
            xn = 1;
            yn = cam->getViewportYSize() / cam->getViewportXSize();
        }
        else {
            xn = cam->getViewportXSize() / cam->getViewportYSize();
            yn = 1;
        }
    }

    xf = xn;
    yf = yn;
    if ( cam->getProjectionMode() != Camera::PROJECTION_MODE_ORTHOGONAL ) {
        yf = 2 * fpd * java::Math::tan(java::Math::toRadians(cam->getFov()) / 2);
        xf = yf * (cam->getViewportXSize() / cam->getViewportYSize());
    }

    double delta = ORIGIN_SIZE;
    double w = ORIGIN_LINE_WIDTH;
    addLine(out, 0, 0, 0, delta, 0, 0, ORIGIN_COLOR, w);
    addLine(out, 0, -delta, 0, 0, delta, 0, ORIGIN_COLOR, w);
    addLine(out, 0, 0, -delta, 0, 0, delta, ORIGIN_COLOR, w);

    addPlane(out, npd, xn, yn);
    addPlane(out, fpd, xf, yf);

    w = FRUSTUM_LINE_WIDTH;
    addLine(out, npd, -xn/2, -yn/2, fpd, -xf/2, -yf/2, FRUSTUM_COLOR, w);
    addLine(out, npd, xn/2, -yn/2, fpd, xf/2, -yf/2, FRUSTUM_COLOR, w);
    addLine(out, npd, xn/2, yn/2, fpd, xf/2, yf/2, FRUSTUM_COLOR, w);
    addLine(out, npd, -xn/2, yn/2, fpd, -xf/2, yf/2, FRUSTUM_COLOR, w);
}

/**
Adds the frame of a plane of the volume, with the cross at its center and
the arrow pointing up.
*/
void CameraVolumePainter::addPlane(GizmoPrimitiveSink* out, double x,
                                   double w, double h)
{
    double lw = FRUSTUM_LINE_WIDTH;
    const ColorRgb& c = FRUSTUM_COLOR;

    addLine(out, x, -w/2, -h/2, x, w/2, -h/2, c, lw);
    addLine(out, x, w/2, -h/2, x, w/2, h/2, c, lw);
    addLine(out, x, w/2, h/2, x, -w/2, h/2, c, lw);
    addLine(out, x, -w/2, h/2, x, -w/2, -h/2, c, lw);
    addLine(out, x, -w/10, -h/10, x, w/10, h/10, c, lw);
    addLine(out, x, w/10, -h/10, x, -w/10, h/10, c, lw);
    addLine(out, x, -w/10, h/2, x, 0, h/2 + h/10, c, lw);
    addLine(out, x, 0, h/2 + h/10, x, w/10, h/2, c, lw);
}

void CameraVolumePainter::addLine(GizmoPrimitiveSink* out, double x1,
                                  double y1, double z1, double x2, double y2,
                                  double z2, const ColorRgb& color,
                                  double lineWidth)
{
    out->addSegment(Vector3Dd(x1, y1, z1), Vector3Dd(x2, y2, z2), color,
        lineWidth, 0.0);
}
