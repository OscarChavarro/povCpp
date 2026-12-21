#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/camera/Camera.h"

constexpr double DoomViewerPlanView::FILL;
constexpr double DoomViewerPlanView::CLEARANCE;

void DoomViewerPlanView::frame(Camera* camera, const Vector3Dd& minimum,
                               const Vector3Dd& maximum)
{
    const Vector3Dd center = minimum.add(maximum).multiply(0.5);
    const Vector3Dd size = maximum.subtract(minimum);
    const double aspect = java::Math::max(1.0, camera->getViewportXSize()) /
        java::Math::max(1.0, camera->getViewportYSize());
    const double halfHeight = java::Math::max(1.0,
        java::Math::max(size.y() / 2.0, size.x() / 2.0 / aspect));

    camera->setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    camera->setOrthogonalZoom(FILL / halfHeight);
    camera->setPosition(Vector3Dd(center.x(), center.y(),
        maximum.z() + CLEARANCE));
    camera->setUpDirect(Vector3Dd(0, 1, 0));
    camera->setFocusedPositionMaintainingOrthogonality(center);
    camera->setNearPlaneDistance(1.0);
    camera->setFarPlaneDistance(2.0 * CLEARANCE + size.z());
}
