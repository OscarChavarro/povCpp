#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/MidiAccompaniment.h"
#include "vsdk/toolkit/media/music/MidiEngine.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiOutput.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

namespace
{

/**
What an `AskedEngine`, which its player deletes, is asked for: where to play from, and where it is
*/
struct EngineLog
{
    java::ArrayList<double> starts;
    bool working;
    bool playing;
    double position;

    EngineLog() : starts(), working(true), playing(false), position(0.0)
    {
    }
};

/**
Keeps where it was asked to play from, and is where the test says
*/
class AskedEngine : public MidiEngine
{
  private:
    EngineLog &log;

  public:
    explicit AskedEngine(EngineLog &inLog) : log(inLog)
    {
    }

    bool play(double second) override
    {
        log.starts.add(second);
        log.position = second;
        log.playing = log.working;
        return log.working;
    }

    void stop() override
    {
        log.playing = false;
    }

    bool isPlaying() const override
    {
        return log.playing;
    }

    double getPosition() const override
    {
        return log.position;
    }

    void setVolume(int, int) override
    {
    }

    void setPan(int, int) override
    {
    }

    void setAudible(int, bool) override
    {
    }
};

class AskedOutput : public MidiOutput
{
  private:
    EngineLog &log;

  public:
    explicit AskedOutput(EngineLog &inLog) : log(inLog)
    {
    }

    java::String getName() const override
    {
        return "asked";
    }

    MidiEngine *createEngine(const MidiSequence &) override
    {
        return new AskedEngine(log);
    }
};

/**
A music of 2 seconds
*/
MidiPlayer *playerOf(MidiOutput &output)
{
    MidiTrack track;
    track.addEvent(MidiEvent::ofChannel(200, MidiEventCommand::NOTE_OFF, 0, 60, 0));
    java::ArrayList<MidiTrack> tracks;
    tracks.add(track);
    return new MidiPlayer(MidiSequence(MidiSequence::ONE_TRACK, 50, tracks), output);
}

} // namespace

TEST(MidiAccompanimentTest, StartsAndGoesOnWhereTheOtherOneIs)
{
    // Arrange
    EngineLog log;
    AskedOutput output(log);
    MidiAccompaniment accompaniment(playerOf(output));

    // Action and assert
    accompaniment.follow(0.0);
    accompaniment.follow(0.5);
    EXPECT_EQ(1, log.starts.size());
    EXPECT_TRUE(log.playing);
    accompaniment.pause();
    EXPECT_FALSE(log.playing);
    accompaniment.follow(5.5);
    ASSERT_EQ(2, log.starts.size());
    EXPECT_NEAR(1.5, log.starts.get(1), 1.0e-9);
    accompaniment.dispose();
    EXPECT_FALSE(log.playing);
}

TEST(MidiAccompanimentTest, StartsAgainWhenItEnds)
{
    // Arrange
    EngineLog log;
    AskedOutput output(log);
    MidiAccompaniment accompaniment(playerOf(output));

    // Action
    accompaniment.follow(1.0);
    log.position = 2.01;
    accompaniment.follow(2.0);

    // Assert
    ASSERT_EQ(2, log.starts.size());
    EXPECT_NEAR(0.0, log.starts.get(1), 1.0e-9);
}

TEST(MidiAccompanimentTest, DoesNotAskAgainInEachFrameWhenNothingPlaysIt)
{
    // Arrange
    EngineLog log;
    log.working = false;
    AskedOutput output(log);
    MidiAccompaniment accompaniment(playerOf(output));

    // Action
    accompaniment.follow(0.0);
    accompaniment.follow(0.1);

    // Assert
    EXPECT_EQ(1, log.starts.size());
}
