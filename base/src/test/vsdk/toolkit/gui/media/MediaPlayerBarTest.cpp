#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"

/*
C++ counterpart of Java's `MediaPlayerBarTest`: the control bar of a media
player in a surface of 800x600 pixels, its panel, the parts found with the ray
of the pointer, the buttons clicked, the button that plays and pauses, and the
knob dragged along the timeline.
*/
namespace {

struct SurfacePoint {
    double x;
    double y;
};

class MediaPlayerBarTest : public ::testing::Test {
protected:
    MediaPlayerBar bar;

    MediaPlayerBarTest()
    {
        bar.reshape(800, 600);
        bar.setDuration(10.0);
    }

    /// Where a point of the scene is seen in the surface: the inverse of `MediaPlayerBar::rayAt`
    SurfacePoint surfacePointOf(const Vector3Dd& point) const
    {
        const Camera* camera = bar.getCamera();
        const double width = bar.getPanelWidth();
        const double height = bar.getPanelHeight();
        const Vector3Dd d = point.subtract(camera->getPosition());
        const double u = -d.dotProduct(camera->getLeft()) * camera->getOrthogonalZoom() / (2.0 * width / height);
        const double v = d.dotProduct(camera->getUp()) * camera->getOrthogonalZoom() / 2.0;
        return SurfacePoint{ bar.getPanelX() + u * width + width / 2.0,
                             bar.getPanelY() + height / 2.0 - v * height };
    }

    /// Where the middle of the top of a part is seen in the surface
    SurfacePoint pointOf(int part) const
    {
        switch ( part ) {
            case MediaPlayerBar::PLAY_PAUSE:
                return surfacePointOf(Vector3Dd(MediaPlayerBar::PLAY_PAUSE_CENTER - 0.3, 0.0,
                    MediaPlayerBar::BUTTON_HEIGHT));
            case MediaPlayerBar::STOP:
                return surfacePointOf(Vector3Dd(MediaPlayerBar::STOP_CENTER, 0.0, MediaPlayerBar::BUTTON_HEIGHT));
            case MediaPlayerBar::TRACK:
                return surfacePointOf(Vector3Dd(10.0, 0.0, MediaPlayerBar::TRACK_HEIGHT));
            case MediaPlayerBar::KNOB:
                return surfacePointOf(Vector3Dd(MediaPlayerBar::TRACK_START, 0.0, MediaPlayerBar::KNOB_HEIGHT));
            default:
                return surfacePointOf(Vector3Dd(16.2, 0.9, 0.0));
        }
    }
};

}

TEST_F(MediaPlayerBarTest, placesTheViewAtTheBottomOfTheSurfaceWithTheTextsAtItsRight)
{
    EXPECT_EQ(bar.getPanelHeight(), static_cast<int>(MediaPlayerBar::PANEL_HEIGHT));
    EXPECT_EQ(bar.getPanelWidth(), 800 - 2 * MediaPlayerBar::MARGIN - MediaPlayerBar::TEXT_SPACE);
    bar.reshape(1600, 600);
    EXPECT_GT(bar.getPanelWidth(), 7 * bar.getPanelHeight());
    EXPECT_LT(bar.getPanelWidth(), 9 * bar.getPanelHeight());
    bar.reshape(800, 600);
    EXPECT_EQ(bar.getPanelX(), (800 - bar.getPanelWidth() - MediaPlayerBar::TEXT_SPACE) / 2);
    EXPECT_EQ(bar.getPanelY(), 600 - MediaPlayerBar::MARGIN - MediaPlayerBar::PANEL_HEIGHT);
    EXPECT_EQ(bar.getViewportY(), static_cast<int>(MediaPlayerBar::MARGIN));
    EXPECT_TRUE(bar.contains(bar.getPanelX() + 1, 550));
    EXPECT_FALSE(bar.contains(400, 100));
    EXPECT_EQ(bar.pickPart(400, 100), static_cast<int>(MediaPlayerBar::NONE));
}

TEST_F(MediaPlayerBarTest, outOfItsBodiesThePointerIsNotForTheBar)
{
    const double top = bar.getPanelY() + 1.0;
    const double x = bar.getPanelX() + bar.getPanelWidth() / 2.0;

    EXPECT_TRUE(bar.contains(x, top));
    EXPECT_EQ(bar.pickPart(x, top), static_cast<int>(MediaPlayerBar::NONE));
    EXPECT_EQ(bar.press(x, top), static_cast<int>(MediaPlayerBar::NONE));
    EXPECT_EQ(bar.release(x, top), static_cast<int>(MediaPlayerBar::NONE));
}

TEST_F(MediaPlayerBarTest, findsEveryPartWithTheRayOfThePointer)
{
    for ( int part = MediaPlayerBar::PLAY_PAUSE; part <= MediaPlayerBar::BASE; part++ ) {
        const SurfacePoint point = pointOf(part);
        EXPECT_EQ(bar.pickPart(point.x, point.y), part);
    }
    EXPECT_LT(pointOf(MediaPlayerBar::PLAY_PAUSE).x, pointOf(MediaPlayerBar::TRACK).x);
    EXPECT_LT(pointOf(MediaPlayerBar::TRACK).x, pointOf(MediaPlayerBar::STOP).x);
}

TEST_F(MediaPlayerBarTest, clicksAButtonReleasedWhereItWasPressed)
{
    const SurfacePoint play = pointOf(MediaPlayerBar::PLAY_PAUSE);
    const SurfacePoint stop = pointOf(MediaPlayerBar::STOP);

    EXPECT_EQ(bar.press(play.x, play.y), static_cast<int>(MediaPlayerBar::PLAY_PAUSE));
    EXPECT_EQ(bar.getPressedPart(), static_cast<int>(MediaPlayerBar::PLAY_PAUSE));
    EXPECT_EQ(bar.release(play.x, play.y), static_cast<int>(MediaPlayerBar::PLAY_PAUSE));
    EXPECT_EQ(bar.getPressedPart(), static_cast<int>(MediaPlayerBar::NONE));

    bar.press(play.x, play.y);
    EXPECT_EQ(bar.release(stop.x, stop.y), static_cast<int>(MediaPlayerBar::NONE));
    EXPECT_EQ(bar.press(stop.x, stop.y), static_cast<int>(MediaPlayerBar::STOP));
    EXPECT_EQ(bar.release(stop.x, stop.y), static_cast<int>(MediaPlayerBar::STOP));
}

TEST_F(MediaPlayerBarTest, theButtonThatPlaysPausesWhileThePlayerPlays)
{
    EXPECT_EQ(bar.getVisibleBodies().size(), 6);
    bar.setState(MediaPlayerBar::PLAYING);
    EXPECT_EQ(bar.getVisibleBodies().size(), 7);
    const SurfacePoint pause = surfacePointOf(Vector3Dd(MediaPlayerBar::PLAY_PAUSE_CENTER - 0.425, 0.0,
        MediaPlayerBar::BUTTON_HEIGHT));
    EXPECT_EQ(bar.pickPart(pause.x, pause.y), static_cast<int>(MediaPlayerBar::PLAY_PAUSE));
    const SurfacePoint gap = surfacePointOf(Vector3Dd(MediaPlayerBar::PLAY_PAUSE_CENTER, 0.0, 0.0));
    EXPECT_EQ(bar.pickPart(gap.x, gap.y), static_cast<int>(MediaPlayerBar::PLAY_PAUSE));
    const SurfacePoint belowTheTrack = surfacePointOf(Vector3Dd(10.0, -1.0, 0.0));
    EXPECT_EQ(bar.pickPart(belowTheTrack.x, belowTheTrack.y), static_cast<int>(MediaPlayerBar::TRACK));
    const SurfacePoint frontOfStop = surfacePointOf(Vector3Dd(MediaPlayerBar::STOP_CENTER,
        -MediaPlayerBar::PLATE_DEPTH / 2.0, -MediaPlayerBar::PLATE_THICKNESS / 2.0));
    EXPECT_EQ(bar.pickPart(frontOfStop.x, frontOfStop.y), static_cast<int>(MediaPlayerBar::STOP));
    bar.setState(MediaPlayerBar::PAUSED);
    EXPECT_EQ(bar.getVisibleBodies().size(), 6);
    EXPECT_DOUBLE_EQ(bar.getColor(MediaPlayerBar::PLAY_PAUSE).r(), 1.0);
}

TEST_F(MediaPlayerBarTest, dragsTheKnobAlongTheTimeline)
{
    const SurfacePoint track = pointOf(MediaPlayerBar::TRACK);

    EXPECT_EQ(bar.press(track.x, track.y), static_cast<int>(MediaPlayerBar::TRACK));
    EXPECT_TRUE(bar.isScrubbing());
    EXPECT_NEAR(bar.getPosition(), 10.0 * (10.0 - MediaPlayerBar::TRACK_START) /
        (MediaPlayerBar::TRACK_END - MediaPlayerBar::TRACK_START), 1.0e-6);
    EXPECT_TRUE(bar.drag(bar.getPanelX() + bar.getPanelWidth() - 1, track.y));
    EXPECT_DOUBLE_EQ(bar.getPosition(), 10.0);
    bar.drag(bar.getPanelX(), track.y);
    EXPECT_DOUBLE_EQ(bar.getPosition(), 0.0);
    EXPECT_EQ(bar.release(bar.getPanelX(), track.y), static_cast<int>(MediaPlayerBar::TRACK));
    EXPECT_FALSE(bar.isScrubbing());
}

TEST_F(MediaPlayerBarTest, thePlateTakesThePointerAndDoesNothing)
{
    const SurfacePoint base = pointOf(MediaPlayerBar::BASE);

    EXPECT_EQ(bar.press(base.x, base.y), static_cast<int>(MediaPlayerBar::BASE));
    EXPECT_FALSE(bar.drag(base.x + 10.0, base.y - 10.0));
    EXPECT_EQ(bar.release(base.x, base.y), static_cast<int>(MediaPlayerBar::NONE));
    EXPECT_DOUBLE_EQ(bar.getPosition(), 0.0);
}

TEST_F(MediaPlayerBarTest, keepsThePositionInsideTheDuration)
{
    bar.setPosition(12.0);
    EXPECT_DOUBLE_EQ(bar.getPosition(), 10.0);
    bar.setPosition(-1.0);
    EXPECT_DOUBLE_EQ(bar.getPosition(), 0.0);
    bar.setPosition(8.0);
    bar.setDuration(4.0);
    EXPECT_DOUBLE_EQ(bar.getPosition(), 4.0);
}

TEST_F(MediaPlayerBarTest, formatsTheTimes)
{
    EXPECT_STREQ(MediaPlayerBar::formatTime(0.0).c_str(), "0:00.00");
    EXPECT_STREQ(MediaPlayerBar::formatTime(61.257).c_str(), "1:01.26");
    EXPECT_STREQ(MediaPlayerBar::formatTime(9.999).c_str(), "0:10.00");
}
