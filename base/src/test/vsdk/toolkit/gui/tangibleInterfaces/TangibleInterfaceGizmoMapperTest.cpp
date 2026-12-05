#include <gtest/gtest.h>

#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Quaterniond.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent2InfinitePlaneGizmoMapper.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent2RayGizmoMapper.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceGizmoMapperTest.java`.
The poses of the marker groups, in the frame of the real camera, are mapped
to the frame of the virtual camera as a mirror: x and y are mirrored and
scaled by 4 times the depth scale (the middle of the frustum over 0.5), and
the depth is inverted (0.5 m maps to the middle of the frustum), clamped and
moved 14 units toward the camera. The default camera is at (0, -5, 1),
looking along +Y with +Z up and +X right; its frustum goes from 0.05 to 100,
so its depth scale is 100.05.

The ray of a ray gizmo is the -Y axis of the marker group, and its roll the
angle of the +Z axis of the group around the ray; the plane of a plane gizmo
has the +Z axis of the group as normal. The event is a reference here: only
a missing gizmo can be tested.
*/

namespace {

const double DEPTH_SCALE = 100.05;

Intersection* noIntersection(const Ray&)
{
    return nullptr;
}

TangibleInterfaceEvent event(const Vector3Dd& position, const Quaterniond& rotation)
{
    return TangibleInterfaceEvent("rayCube", position, rotation);
}

Quaterniond identity()
{
    return Quaterniond(Vector3Dd(0, 0, 0), 1);
}

void expectVector(const Vector3Dd& actual, double x, double y, double z)
{
    EXPECT_NEAR(actual.x(), x, 1e-9);
    EXPECT_NEAR(actual.y(), y, 1e-9);
    EXPECT_NEAR(actual.z(), z, 1e-9);
}

} // namespace

TEST(TangibleInterfaceGizmoMapperTest, given_markerPositions_when_mappingThemToARay_then_mirrorThemAndInvertTheirDepth)
{
    // 1. Arrange
    Camera camera;
    TangibleInterfaceEvent2RayGizmoMapper mapper(&camera);
    const Vector3Dd positions[] = {
        Vector3Dd(0, 0, 0.5),       // the middle of the frustum
        Vector3Dd(0.1, -0.2, 0.25), // twice as deep, mirrored
        Vector3Dd(0, 0, 0.01),      // clamped at 2.5 times the depth scale
        Vector3Dd(0, 0, 100)        // behind the camera, by the offset
    };
    const double middle = DEPTH_SCALE / 2;
    const double expected[][3] = {
        {0, -5 + middle - 14, 1},
        {-0.1 * 4 * DEPTH_SCALE, -5 + 2 * middle - 14, 1 + 0.2 * 4 * DEPTH_SCALE},
        {0, -5 + 2.5 * DEPTH_SCALE - 14, 1},
        {0, -5 + DEPTH_SCALE * 0.25 / 100 - 14, 1}
    };

    for ( int i = 0; i < 4; i++ ) {
        RayGizmo gizmo(&noIntersection, 0);

        // Action
        mapper.map(event(positions[i], identity()), &gizmo);

        // Assert
        RayGizmo::RaySnapshot* snapshot = gizmo.acquireSnapshot();
        ASSERT_NE(snapshot, nullptr);
        const Ray& ray = snapshot->rays.get(0);
        expectVector(ray.getOrigin(), expected[i][0], expected[i][1], expected[i][2]);
        expectVector(ray.getDirection(), 0, 0, -1);
    }
}

TEST(TangibleInterfaceGizmoMapperTest, given_markerRotations_when_mappingThemToARay_then_rotateItsDirectionAndRoll)
{
    // 1. Arrange
    Camera camera;
    TangibleInterfaceEvent2RayGizmoMapper mapper(&camera);
    const double half = std::sqrt(0.5);
    const Quaterniond rotations[] = {
        identity(),
        Quaterniond(Vector3Dd(half, 0, 0), half), // 90 degrees around X
        Quaterniond(Vector3Dd(0, half, 0), half)  // 90 degrees around Y
    };
    const double directions[][3] = {{0, 0, -1}, {0, -1, 0}, {0, 0, -1}};
    const double rolls[] = {-M_PI / 2, M_PI, 0};

    for ( int i = 0; i < 3; i++ ) {
        RayGizmo gizmo(&noIntersection, 0);

        // Action
        mapper.map(event(Vector3Dd(0, 0, 0.5), rotations[i]), &gizmo);

        // Assert
        RayGizmo::RaySnapshot* snapshot = gizmo.acquireSnapshot();
        ASSERT_NE(snapshot, nullptr);
        Vector3Dd direction = snapshot->rays.get(0).getDirection();
        expectVector(direction, directions[i][0], directions[i][1], directions[i][2]);
        EXPECT_NEAR(snapshot->rotationAngleInRadians, rolls[i], 1e-9) << "rotation " << i;
    }
}

TEST(TangibleInterfaceGizmoMapperTest, given_markerPoses_when_mappingThemToAPlane_then_itsNormalIsTheGroupZAxis)
{
    // 1. Arrange
    Camera camera;
    TangibleInterfaceEvent2InfinitePlaneGizmoMapper mapper(&camera);
    const double half = std::sqrt(0.5);
    const Quaterniond rotations[] = {
        identity(),
        Quaterniond(Vector3Dd(half, 0, 0), half),
        Quaterniond(Vector3Dd(0, half, 0), half)
    };
    const double normals[][3] = {{0, 1, 0}, {0, 0, -1}, {1, 0, 0}};

    for ( int i = 0; i < 3; i++ ) {
        InfinitePlaneGizmo gizmo;

        // Action
        mapper.map(event(Vector3Dd(0.1, -0.2, 0.25), rotations[i]), &gizmo);

        // Assert
        InfinitePlaneGizmo::PlaneSnapshot* snapshot = gizmo.acquireSnapshot();
        ASSERT_NE(snapshot, nullptr);
        // The plane is placed as the ray of the same pose
        expectVector(snapshot->point, -0.1 * 4 * DEPTH_SCALE, -5 + DEPTH_SCALE - 14,
                     1 + 0.2 * 4 * DEPTH_SCALE);
        expectVector(snapshot->normal, normals[i][0], normals[i][1], normals[i][2]);
        delete snapshot;
    }
}

TEST(TangibleInterfaceGizmoMapperTest, given_noEventOrGizmo_when_mappingToAPlane_then_nothingChanges)
{
    // 1. Arrange
    Camera camera;
    TangibleInterfaceEvent2InfinitePlaneGizmoMapper mapper(&camera);
    InfinitePlaneGizmo gizmo;

    // Action
    mapper.map(event(Vector3Dd(0, 0, 0.5), identity()), nullptr);

    // Assert
    EXPECT_EQ(gizmo.acquireSnapshot(), nullptr);
}
