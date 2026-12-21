#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBarController.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"
#include "../../media/sound/FakePcmSoundOutput.h"

/*
C++ counterpart of Java's `MediaPlayerBarControllerTest`: the mouse events
over the bar of a sound of 10 seconds, in a surface of 800x600 pixels, and
what its player does.
*/
namespace {

const double DURATION = 10.0;

java::ArrayList<unsigned char> tenBytes()
{
    java::ArrayList<unsigned char> data;
    for ( int i = 0; i < 10; i++ ) {
        data.add(0);
    }
    return data;
}

class MediaPlayerBarControllerTest : public ::testing::Test {
protected:
    PcmSound sound;
    FakePcmSoundOutput output;
    PcmSoundPlayer player;
    MediaPlayerBar bar;
    MediaPlayerBarController controller;

    MediaPlayerBarControllerTest()
        : sound(1, 1, 8, tenBytes()), output(DURATION), player(sound, output), bar(), controller(bar)
    {
        bar.reshape(800, 600);
        controller.showPlayer(&player, "DSPISTOL");
    }

    /// An event of the button 1 on the middle line of the bar, at a place along it in the units of the scene
    MouseEvent eventAt(double along) const
    {
        const double pixelsPerUnit = bar.getPanelHeight() * bar.getCamera()->getOrthogonalZoom() / 2.0;
        MouseEvent e;
        e.setButton(MouseEvent::BUTTON1);
        e.setX(static_cast<int>(java::Math::floor(bar.getPanelX() + bar.getPanelWidth() / 2.0 +
            (along - MediaPlayerBar::PLATE_LENGTH / 2.0) * pixelsPerUnit + 0.5)));
        e.setY(bar.getPanelY() + bar.getPanelHeight() / 2);
        return e;
    }

    void click(double along)
    {
        const MouseEvent e = eventAt(along);
        EXPECT_TRUE(controller.processMousePressedEvent(e));
        EXPECT_TRUE(controller.processMouseReleasedEvent(e));
    }
};

}

TEST_F(MediaPlayerBarControllerTest, theSameButtonPlaysAndPausesAndTheOtherStops)
{
    EXPECT_STREQ(bar.getTitle().c_str(), "DSPISTOL");
    EXPECT_DOUBLE_EQ(bar.getDuration(), DURATION);
    EXPECT_FALSE(controller.isAnimated());
    click(MediaPlayerBar::PLAY_PAUSE_CENTER);
    EXPECT_EQ(bar.getState(), static_cast<int>(MediaPlayerBar::PLAYING));
    EXPECT_TRUE(controller.isAnimated());
    output.advance(3.0);
    controller.update();
    EXPECT_DOUBLE_EQ(bar.getPosition(), 3.0);
    click(MediaPlayerBar::PLAY_PAUSE_CENTER);
    EXPECT_EQ(bar.getState(), static_cast<int>(MediaPlayerBar::PAUSED));
    click(MediaPlayerBar::STOP_CENTER);
    EXPECT_EQ(bar.getState(), static_cast<int>(MediaPlayerBar::STOPPED));
    EXPECT_DOUBLE_EQ(bar.getPosition(), 0.0);
}

TEST_F(MediaPlayerBarControllerTest, theSoundWaitsWhileItsKnobIsDraggedAndGoesOnFromThere)
{
    const double middle = (MediaPlayerBar::TRACK_START + MediaPlayerBar::TRACK_END) / 2.0;

    click(MediaPlayerBar::PLAY_PAUSE_CENTER);
    controller.processMousePressedEvent(eventAt(middle));
    EXPECT_EQ(player.getState(), static_cast<int>(PcmSoundPlayer::PAUSED));
    EXPECT_NEAR(player.getPosition(), 5.0, 0.2);
    EXPECT_TRUE(controller.processMouseDraggedEvent(eventAt(MediaPlayerBar::PLATE_LENGTH + 5.0)));
    EXPECT_DOUBLE_EQ(player.getPosition(), DURATION);
    controller.processMouseDraggedEvent(eventAt(middle));
    controller.processMouseReleasedEvent(eventAt(middle));
    EXPECT_EQ(player.getState(), static_cast<int>(PcmSoundPlayer::PLAYING));
    EXPECT_NEAR(bar.getPosition(), 5.0, 0.2);
    player.pause();
    click(middle);
    EXPECT_EQ(player.getState(), static_cast<int>(PcmSoundPlayer::PAUSED));
}

TEST_F(MediaPlayerBarControllerTest, thereIsOneMoreFrameAfterTheEndOfTheSound)
{
    click(MediaPlayerBar::PLAY_PAUSE_CENTER);
    output.advance(DURATION);
    EXPECT_TRUE(controller.isAnimated());
    controller.update();
    EXPECT_EQ(bar.getState(), static_cast<int>(MediaPlayerBar::STOPPED));
    EXPECT_FALSE(controller.isAnimated());
}

TEST_F(MediaPlayerBarControllerTest, theEventsOutOfTheBarAreNotItsOwn)
{
    MouseEvent out = eventAt(MediaPlayerBar::PLATE_LENGTH / 2.0);
    out.setY(10);
    MouseEvent other = eventAt(MediaPlayerBar::PLAY_PAUSE_CENTER);
    other.setButton(MouseEvent::BUTTON3);

    EXPECT_FALSE(controller.processMousePressedEvent(out));
    EXPECT_FALSE(controller.processMousePressedEvent(other));
    EXPECT_FALSE(controller.processMouseDraggedEvent(out));
    EXPECT_FALSE(controller.processMouseReleasedEvent(out));
    EXPECT_FALSE(controller.processMouseMovedEvent(out));
    EXPECT_TRUE(controller.processMouseMovedEvent(other));
    EXPECT_EQ(bar.getHoveredPart(), static_cast<int>(MediaPlayerBar::PLAY_PAUSE));
    controller.showPlayer(nullptr, "");
    EXPECT_TRUE(output.isDisposed());
    EXPECT_FALSE(controller.processMousePressedEvent(eventAt(MediaPlayerBar::STOP_CENTER)));
    EXPECT_FALSE(controller.isAnimated());
}
