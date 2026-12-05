#ifndef __INFINITE_PLANE_GIZMO__
#define __INFINITE_PLANE_GIZMO__

#include <ctime>
#include <pthread.h>

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"

class Camera;

class InfinitePlaneGizmo {
public:
    static const double DEFAULT_DISABLE_TIME;
    static const ColorRgb DEFAULT_FRAME_COLOR;

    class PlaneSnapshot {
    public:
        InfinitePlane plane;
        Vector3Dd point;
        Vector3Dd normal;

        PlaneSnapshot();
        PlaneSnapshot(const InfinitePlane& plane, const Vector3Dd& point, const Vector3Dd& normal);
    };

    InfinitePlaneGizmo();
    ~InfinitePlaneGizmo();

    void setPlane(const InfinitePlane& plane, const Vector3Dd& point, const Vector3Dd& normal);
    void setPlane(const Vector3Dd& point, const Vector3Dd& normal);
    PlaneSnapshot* acquireSnapshot();
    void update();
    InfinitePlane getPlane() const;
    Vector3Dd getPoint() const;
    Vector3Dd getNormal() const;
    bool isVisible() const;
    void setVisible(bool visible);
    double getDisableAfterElapsedSeconds() const;
    void setDisableAfterElapsedSeconds(double disableAfterElapsedSeconds);
    std::time_t getLastDataTime() const;
    std::time_t getPreviousDataTime() const;
    ColorRgb getFrameColor() const;
    void setFrameColor(const ColorRgb& frameColor);

    /**
    Builds the square frame that represents the plane of this gizmo, as seen
    from a camera: a square centered at the point of the plane, contained in
    it, oriented so one of its sides is as parallel as possible to the screen,
    and sized so it covers a fixed fraction of the area of the viewport (the
    more the plane is seen edge-on, the larger it is, up to a limit).

    @param camera camera that views the gizmo; its vectors are updated
    @param outCorners the 4 corners of the frame, in the order they are drawn
    as a closed contour
    @return false if the plane is degenerate (the Java version returns null)
    */
    bool buildFrameCorners(Camera* camera, Vector3Dd outCorners[4]) const;

private:
    pthread_mutex_t pendingMutex;
    PlaneSnapshot* pendingSnapshot;

    InfinitePlane currentPlane;
    Vector3Dd currentPoint;
    Vector3Dd currentNormal;

    std::time_t lastDataTime;
    std::time_t previousDataTime;
    bool visible;
    double disableAfterElapsedSeconds;
    ColorRgb frameColor;

    /// Fraction of the visible area of the viewport the frame of the plane
    /// should cover
    static const double VIEWPORT_AREA_FRACTION;
    /// Lower bound for the cosine of the angle between the normal of the
    /// plane and the front vector of the camera, so the frame does not grow
    /// without bound when the plane is seen edge-on
    static const double MIN_PROJECTED_COSINE;

    static Vector3Dd buildTangent(const Vector3Dd& normal,
                                  const Camera* camera);
    static double calculateHalfSide(const Camera* camera,
                                    const Vector3Dd& center,
                                    const Vector3Dd& normal);
    void recordDataArrival();
    bool inactivityThresholdExceeded() const;
};

#endif
