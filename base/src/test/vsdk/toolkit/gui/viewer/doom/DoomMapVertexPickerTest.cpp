#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPicker.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"

/*
C++ counterpart of Java's `DoomMapVertexPickerTest`: vertices at (0, 0) and
(100, 0) and a surface with another one at (50, 0), in a plan view where a map
unit is a pixel and (0, 0) is the pixel (200, 100).
*/
namespace {

DoomMapVertexPicker picker(int surfaceKind)
{
    java::ArrayList<DoomMapVertexColumn> columns;
    for ( int i = 0; i < 2; i++ ) {
        java::ArrayList<int> heights;
        heights.add(0);
        heights.add(128);
        columns.add(DoomMapVertexColumn(i, Vector2Di(100 * i, 0), heights));
    }
    java::ArrayList<Vector3Dd> vertices;
    vertices.add(Vector3Dd(0.1, 0, 0));
    vertices.add(Vector3Dd(50, 0, 0));
    DoomMapVertexPicker made(columns);
    made.addSurface(DoomSurface(surfaceKind, java::String(), 0, vertices, java::ArrayList<Vector2Dd>()));
    return made;
}

void placePlanCamera(Camera* camera)
{
    const double half = 100.0 * DoomViewerPlanView::FILL;
    camera->updateViewportResize(400, 200);
    DoomViewerPlanView::frame(camera, Vector3Dd(-half, -half, 0), Vector3Dd(half, half, 128));
}

}

TEST(DoomMapVertexPickerTest, given_pointerNearAVertexOfTheMap_when_picked_then_itsIndex)
{
    // Arrange
    Camera camera;
    DoomMapVertexPick pick;
    placePlanCamera(&camera);

    // Action
    const bool picked = picker(DoomSurface::FLOOR).pick(&camera, 293.0, 106.0, &pick);

    // Assert
    EXPECT_TRUE(picked);
    EXPECT_EQ(pick.getKind(), DoomMapVertexPick::MAP_VERTEX);
    EXPECT_EQ(pick.getVertex(), 1);
    EXPECT_TRUE(pick.getNote().isEmpty());
}

TEST(DoomMapVertexPickerTest, given_vertexOfTheModelOnAVertexOfTheMap_when_picked_then_theOneOfTheMap)
{
    // Arrange
    Camera camera;
    DoomMapVertexPick pick;
    placePlanCamera(&camera);

    // Action
    const bool picked = picker(DoomSurface::FLOOR).pick(&camera, 202.0, 100.0, &pick);

    // Assert
    EXPECT_TRUE(picked);
    EXPECT_EQ(pick.getKind(), DoomMapVertexPick::MAP_VERTEX);
    EXPECT_EQ(pick.getVertex(), 0);
}

TEST(DoomMapVertexPickerTest, given_vertexThatOnlyTheModelHas_when_picked_then_itsKindAndNoIndex)
{
    // Arrange
    Camera camera;
    DoomMapVertexPick floor;
    DoomMapVertexPick wall;
    placePlanCamera(&camera);

    // Action
    const bool floorPicked = picker(DoomSurface::FLOOR).pick(&camera, 252.0, 97.0, &floor);
    const bool wallPicked = picker(DoomSurface::WALL).pick(&camera, 252.0, 97.0, &wall);

    // Assert
    EXPECT_TRUE(floorPicked);
    EXPECT_EQ(floor.getKind(), DoomMapVertexPick::BSP_VERTEX);
    EXPECT_EQ(floor.getVertex(), -1);
    EXPECT_STREQ(floor.getNote().c_str(), "BSP only, not in vertices[]");
    EXPECT_TRUE(wallPicked);
    EXPECT_EQ(wall.getKind(), DoomMapVertexPick::TEXTURE_VERTEX);
    EXPECT_STREQ(wall.getNote().c_str(), "Texture only, not in vertices[]");
}

TEST(DoomMapVertexPickerTest, given_pointerFarFromEveryVertex_when_picked_then_none)
{
    // Arrange
    Camera camera;
    DoomMapVertexPick pick;
    placePlanCamera(&camera);

    // Action / Assert
    EXPECT_FALSE(picker(DoomSurface::FLOOR).pick(&camera, 225.0, 100.0, &pick));
    EXPECT_FALSE(picker(DoomSurface::FLOOR).pick(&camera, 200.0, 126.0, &pick));
}
