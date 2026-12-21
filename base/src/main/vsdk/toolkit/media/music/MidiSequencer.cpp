#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiSequencer.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/music/MidiTempoMap.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"

constexpr int MidiSequencer::SAMPLE_RATE;
constexpr int MidiSequencer::STEREO;
constexpr int MidiSequencer::PERIODS_PER_SECOND;
constexpr int MidiSequencer::PERIODS_AHEAD;

MidiSequencer::MidiSequencer(const MidiSequence &sequence, MidiSynthesizer &inSynthesizer, SoundDevice &inDevice)
    : synthesizer(inSynthesizer), device(inDevice), events(sequence.getEventsInOrder())
{
    const MidiTempoMap map(sequence);
    for (int i = 0; i < static_cast<int>(events.size()); i++)
    {
        times.add(map.getSeconds(events.get(i).getTick()));
    }
    for (int i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        volumes[i] = MidiPlayer::OF_THE_SEQUENCE;
        pans[i] = MidiPlayer::OF_THE_SEQUENCE;
        audible[i] = true;
    }
    playing = false;
    looping = false;
    nextEvent = 0;
    start = 0.0;
    framesGiven = 0;
    lastFillTime = 0;
}

bool MidiSequencer::play(double second)
{
    goTo(second);
    if (isPlaying())
    {
        return true;
    }
    playing = device.open(SAMPLE_RATE, STEREO, SAMPLE_RATE / PERIODS_PER_SECOND, this);
    return playing;
}

void MidiSequencer::stop()
{
    if (playing)
    {
        start = getPosition();
        playing = false;
        device.close();
        synthesizer.reset(SAMPLE_RATE);
    }
}

bool MidiSequencer::isPlaying() const
{
    return playing && device.isOpen();
}

double MidiSequencer::getPosition() const
{
    return playing ? getHeardPosition() : start;
}

double MidiSequencer::getHeardPosition() const
{
    const ReentrantLockGuard guard(mutex);
    if (framesGiven == 0)
    {
        return start;
    }
    const double rate = java::Math::max(1, device.getSampleRate());
    const double period = device.getFramesPerPeriod() / rate;
    const double since = (java::System::nanoTime() - lastFillTime) * 1.0e-9;
    const double position =
        start + java::Math::max(0.0, framesGiven / rate - PERIODS_AHEAD * period + java::Math::min(period, since));
    // The end of the sequence is heard yet when the samples given are of its start
    return position < 0.0 ? position + times.get(times.size() - 1) : position;
}

void MidiSequencer::setLooping(bool inLooping)
{
    const ReentrantLockGuard guard(mutex);
    looping = inLooping;
}

void MidiSequencer::setVolume(int channel, int volume)
{
    const ReentrantLockGuard guard(mutex);
    volumes[channel] = volume;
    changeMixerValue(channel, MidiEventController::VOLUME, volume, GeneralMidi::DEFAULT_VOLUME);
}

void MidiSequencer::setPan(int channel, int pan)
{
    const ReentrantLockGuard guard(mutex);
    pans[channel] = pan;
    changeMixerValue(channel, MidiEventController::PAN, pan, GeneralMidi::CENTERED_PAN);
}

void MidiSequencer::changeMixerValue(int channel, MidiEventController controller, int value, int defaultValue)
{
    if (playing)
    {
        synthesizer.processEvent(MidiEvent::ofController(
            0, channel, controller,
            value == MidiPlayer::OF_THE_SEQUENCE ? findValue(channel, controller, defaultValue) : value));
    }
}

void MidiSequencer::setAudible(int channel, bool inAudible)
{
    const ReentrantLockGuard guard(mutex);
    audible[channel] = inAudible;
    synthesizer.setChannelAudible(channel, inAudible);
}

int MidiSequencer::findValue(int channel, MidiEventController controller, int defaultValue) const
{
    for (int i = nextEvent - 1; i >= 0; i--)
    {
        const MidiEvent &event = events.get(i);
        if (event.getChannel() == channel && event.getController() == controller)
        {
            return event.getData(1);
        }
    }
    return defaultValue;
}

void MidiSequencer::goTo(double seconds)
{
    const ReentrantLockGuard guard(mutex);
    start = seconds;
    framesGiven = 0;
    nextEvent = 0;
    prepare();
}

void MidiSequencer::prepare()
{
    synthesizer.reset(device.isOpen() ? device.getSampleRate() : SAMPLE_RATE);
    for (int channel = 0; channel < GeneralMidi::CHANNELS; channel++)
    {
        synthesizer.setChannelAudible(channel, audible[channel]);
        giveMixerValue(channel, MidiEventController::VOLUME, volumes[channel]);
        giveMixerValue(channel, MidiEventController::PAN, pans[channel]);
    }
    while (nextEvent < static_cast<int>(times.size()) && times.get(nextEvent) < start)
    {
        const MidiEvent &event = events.get(nextEvent);
        if (!event.isKeyPress() && !event.isKeyRelease())
        {
            give(event);
        }
        nextEvent++;
    }
}

void MidiSequencer::giveMixerValue(int channel, MidiEventController controller, int value)
{
    if (value != MidiPlayer::OF_THE_SEQUENCE)
    {
        synthesizer.processEvent(MidiEvent::ofController(0, channel, controller, value));
    }
}

void MidiSequencer::give(const MidiEvent &event)
{
    if (!event.isOfChannel())
    {
        return;
    }
    const int channel = event.getChannel();
    if ((event.getController() == MidiEventController::VOLUME && volumes[channel] != MidiPlayer::OF_THE_SEQUENCE) ||
        (event.getController() == MidiEventController::PAN && pans[channel] != MidiPlayer::OF_THE_SEQUENCE))
    {
        return;
    }
    synthesizer.processEvent(event);
}

void MidiSequencer::fill(short *samples, int frames)
{
    const ReentrantLockGuard guard(mutex);
    const int rate = device.getSampleRate();
    if (framesGiven == 0)
    {
        // The rate of the device is known only after it is open
        nextEvent = 0;
        prepare();
    }
    int given = 0;
    while (given < frames)
    {
        while (nextEvent < static_cast<int>(times.size()) && frameOf(nextEvent, rate) <= framesGiven + given)
        {
            give(events.get(nextEvent));
            nextEvent++;
        }
        if (looping && nextEvent > 0 && nextEvent == static_cast<int>(times.size()) && times.get(nextEvent - 1) > 0.0)
        {
            startAgain(framesGiven + given, rate);
            continue;
        }
        int count = frames - given;
        if (nextEvent < static_cast<int>(times.size()))
        {
            count = static_cast<int>(
                java::Math::min(static_cast<double>(count), frameOf(nextEvent, rate) - framesGiven - given));
        }
        synthesizer.render(samples, given, count);
        given += count;
    }
    framesGiven += frames;
    lastFillTime = java::System::nanoTime();
}

void MidiSequencer::startAgain(long frame, int rate)
{
    start = -static_cast<double>(frame) / rate;
    nextEvent = 0;
    for (int channel = 0; channel < GeneralMidi::CHANNELS; channel++)
    {
        give(MidiEvent::ofController(0, channel, MidiEventController::ALL_NOTES_OFF, 0));
        give(MidiEvent::ofController(0, channel, MidiEventController::VOLUME, GeneralMidi::DEFAULT_VOLUME));
        give(MidiEvent::ofController(0, channel, MidiEventController::EXPRESSION, GeneralMidi::FULL_EXPRESSION));
        give(MidiEvent::ofController(0, channel, MidiEventController::PAN, GeneralMidi::CENTERED_PAN));
        give(MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, channel, 0, 0));
        give(MidiEvent::ofChannel(0, MidiEventCommand::PITCH_BEND, channel, 0, GeneralMidi::CENTERED_BEND >> 7));
    }
}

double MidiSequencer::frameOf(int event, int rate) const
{
    return java::Math::ceil((times.get(event) - start) * rate);
}
