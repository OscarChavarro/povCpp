#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiOutputPort.h"
#include "vsdk/toolkit/media/music/MidiPortSynthesizer.h"

namespace
{

/**
Keeps the messages that it receives, as numbers, and their times
*/
class ListeningPort : public MidiOutputPort
{
  public:
    java::ArrayList<java::String> messages;
    java::ArrayList<double> times;
    double time;

    ListeningPort() : messages(), times(), time(10.0)
    {
    }

    java::String getName() const override
    {
        return "test";
    }

    bool isConnected() const override
    {
        return true;
    }

    double getTime() const override
    {
        return time;
    }

    void send(const unsigned char *message, int length, double inTime) override
    {
        java::String text;
        for (int i = 0; i < length; i++)
        {
            text += i == 0 ? "" : " ";
            text += java::String::valueOf(static_cast<int>(message[i]));
        }
        messages.add(text);
        times.add(inTime);
    }

    void forget()
    {
        messages.clear();
        times.clear();
    }
};

MidiEvent note(int velocity)
{
    return MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 2, 60, velocity);
}

} // namespace

TEST(MidiPortSynthesizerTest, SendsTheLastValuesOfAChannelBeforeItsFirstNote)
{
    // Arrange
    ListeningPort port;
    MidiPortSynthesizer synthesizer(port);

    // Action
    synthesizer.reset(1000);
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, 2, 10, 0));
    synthesizer.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, 2, 30, 0));
    synthesizer.processEvent(MidiEvent::ofController(0, 2, MidiEventController::VOLUME, 90));
    const long before = port.messages.size();
    synthesizer.processEvent(note(100));

    // Assert: all the controllers reset, the pan, the volume, the program, the bend and the note
    EXPECT_EQ(0, before);
    ASSERT_EQ(6, port.messages.size());
    EXPECT_STREQ("178 121 0", port.messages.get(0).c_str());
    EXPECT_STREQ("178 10 64", port.messages.get(1).c_str());
    EXPECT_STREQ("178 7 90", port.messages.get(2).c_str());
    EXPECT_STREQ("194 30", port.messages.get(3).c_str());
    EXPECT_STREQ("226 0 64", port.messages.get(4).c_str());
    EXPECT_STREQ("146 60 100", port.messages.get(5).c_str());
}

TEST(MidiPortSynthesizerTest, EachMessageHasTheTimeOfItsFrame)
{
    // Arrange
    ListeningPort port;
    MidiPortSynthesizer synthesizer(port);
    short samples[2000];
    for (int i = 0; i < 2000; i++)
    {
        samples[i] = 7;
    }

    // Action
    synthesizer.reset(1000);
    synthesizer.processEvent(note(100));
    synthesizer.render(samples, 0, 250);
    synthesizer.render(samples, 250, 250);
    port.forget();
    synthesizer.processEvent(note(0));
    port.time = 20.0;
    synthesizer.processEvent(note(50));
    synthesizer.render(samples, 500, 100);
    synthesizer.processEvent(note(0));

    // Assert: the frames that come late move the next ones
    EXPECT_EQ(0, samples[500]);
    ASSERT_EQ(3, port.times.size());
    EXPECT_NEAR(10.5, port.times.get(0), 1.0e-9);
    EXPECT_NEAR(20.0, port.times.get(1), 1.0e-9);
    EXPECT_NEAR(20.1, port.times.get(2), 1.0e-9);
}

TEST(MidiPortSynthesizerTest, SilencesTheChannelsUsedAndMutesWithTheVolume)
{
    // Arrange
    ListeningPort port;
    MidiPortSynthesizer synthesizer(port);
    synthesizer.reset(1000);
    synthesizer.processEvent(note(100));
    port.forget();

    // Action
    synthesizer.setChannelAudible(2, false);
    synthesizer.processEvent(MidiEvent::ofController(0, 2, MidiEventController::VOLUME, 80));
    synthesizer.setChannelAudible(2, true);
    synthesizer.reset(1000);
    synthesizer.reset(1000);

    // Assert: a second reset has nothing to silence
    ASSERT_EQ(5, port.messages.size());
    EXPECT_STREQ("178 7 0", port.messages.get(0).c_str());
    EXPECT_STREQ("178 7 0", port.messages.get(1).c_str());
    EXPECT_STREQ("178 7 80", port.messages.get(2).c_str());
    EXPECT_STREQ("178 123 0", port.messages.get(3).c_str());
    EXPECT_STREQ("178 120 0", port.messages.get(4).c_str());
}
