#ifndef __TANGIBLE_INTERFACE_EVENT_2_RAY_GIZMO_MAPPER__
#define __TANGIBLE_INTERFACE_EVENT_2_RAY_GIZMO_MAPPER__

class Camera;
class RayGizmo;
class TangibleInterfaceEvent;

#include "vsdk/toolkit/common/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class TangibleInterfaceEvent2RayGizmoMapper {
private:
    static const Vector3Dd MARKER_INTO_SCENE;
    static const double DISTANCE_FACTOR;
    static const double MAX_GIZMO_DEPTH_FACTOR;
    /**
    Distance the gizmo is moved toward the camera. Pending review: it leaves
    the gizmo behind the camera when the marker is far from the real camera.
    */
    static const double GIZMO_DEPTH_OFFSET;

    Camera* camera;

    static double computeRollAngle(
        const Quaterniond& rotation,
        const Vector3Dd& worldDirection,
        const Vector3Dd& camRight,
        const Vector3Dd& camUp,
        const Vector3Dd& camFront);

public:
    explicit TangibleInterfaceEvent2RayGizmoMapper(Camera* camera);
    void map(const TangibleInterfaceEvent& event, RayGizmo* gizmo);
};

#endif
