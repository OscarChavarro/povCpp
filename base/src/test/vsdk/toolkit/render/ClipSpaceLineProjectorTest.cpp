#include <gtest/gtest.h>

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/media/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/ClipSpaceLineProjector.h"

/*
C++ counterpart of Java's `ClipSpaceLineProjectorTest`.
*/
namespace {
const double EPS = 1.0e-6;

void setUpCamera(Camera& camera)
{
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(10, 0, 0));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
}
}

TEST(ClipSpaceLineProjectorTest, given_segmentInFrontOfTheCamera_when_projected_then_isAdded)
{
    // 1. Arrange
    Camera camera;
    setUpCamera(camera);
    ClipSpaceLineProjector projector(&camera);
    Calligraphic2DBuffer lines;

    // Action
    bool added = projector.addSegment(&lines, Vector3Dd(0, 0, 0),
                                      Vector3Dd(0, 0, 1));

    // Assert
    EXPECT_TRUE(added);
    ASSERT_EQ(lines.getNumLines(), 1);
    double x0, y0, x1, y1;
    lines.get2DLine(0, x0, y0, x1, y1);
    // The origin is at the center of the image
    EXPECT_NEAR(x0, 0.0, EPS);
    EXPECT_NEAR(y0, 0.0, EPS);
    EXPECT_GT(y1, 0.0);
}

TEST(ClipSpaceLineProjectorTest, given_segmentBehindTheCamera_when_projected_then_isNotAdded)
{
    // 1. Arrange
    Camera camera;
    setUpCamera(camera);
    ClipSpaceLineProjector projector(&camera);
    Calligraphic2DBuffer lines;

    // Action
    bool added = projector.addSegment(&lines,
        Matrix4x4d().withTranslation(Vector3Dd(20, 0, 0)),
        Vector3Dd(0, 0, 0), Vector3Dd(0, 1, 0));

    // Assert
    EXPECT_FALSE(added);
    EXPECT_EQ(lines.getNumLines(), 0);
}

TEST(ClipSpaceLineProjectorTest, given_points_when_projected_then_onlyVisibleOnesAreAddedAsDegenerateSegments)
{
    // 1. Arrange
    Camera camera;
    setUpCamera(camera);
    ClipSpaceLineProjector projector(&camera);
    Calligraphic2DBuffer lines;

    // Action
    bool visible = projector.addPoint(&lines, Vector3Dd(0, 0, 0));
    bool hidden = projector.addPoint(&lines, Vector3Dd(20, 0, 0));

    // Assert
    EXPECT_TRUE(visible);
    EXPECT_FALSE(hidden);
    ASSERT_EQ(lines.getNumLines(), 1);
    double x0, y0, x1, y1;
    lines.get2DLine(0, x0, y0, x1, y1);
    EXPECT_LT(Vector3Dd::distance(Vector3Dd(x0, y0, 0), Vector3Dd(x1, y1, 0)),
              EPS);
}
