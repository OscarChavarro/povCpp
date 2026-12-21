#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/MidiEngine.h"
#include "vsdk/toolkit/media/music/MidiOutput.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiTempoMap.h"

constexpr double MidiPlayer::TAIL;
constexpr int MidiPlayer::OF_THE_SEQUENCE;

MidiPlayer::MidiPlayer(const MidiSequence &inSequence, MidiOutput &output)
    : sequence(inSequence), duration(MidiTempoMap(inSequence).getSeconds(inSequence.getLastTick()))
{
    for (int i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        volumes[i] = OF_THE_SEQUENCE;
        pans[i] = OF_THE_SEQUENCE;
        audible[i] = true;
    }
    engine = output.createEngine(inSequence);
    state = MidiPlayerState::STOPPED;
    start = 0.0;
}

MidiPlayer::~MidiPlayer()
{
    engine->stop();
    delete engine;
}

void MidiPlayer::setOutput(MidiOutput &output)
{
    const bool playing = state == MidiPlayerState::PLAYING;
    pause();
    delete engine;
    engine = output.createEngine(sequence);
    for (int i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        engine->setVolume(i, volumes[i]);
        engine->setPan(i, pans[i]);
        engine->setAudible(i, audible[i]);
    }
    if (playing)
    {
        play();
    }
}

double MidiPlayer::getPosition() const
{
    return state == MidiPlayerState::PLAYING ? java::Math::min(duration, engine->getPosition()) : start;
}

bool MidiPlayer::play()
{
    if (state == MidiPlayerState::PLAYING)
    {
        return true;
    }
    if (start >= duration)
    {
        start = 0.0;
    }
    if (!engine->play(start))
    {
        return false;
    }
    state = MidiPlayerState::PLAYING;
    return true;
}

void MidiPlayer::pause()
{
    if (state == MidiPlayerState::PLAYING)
    {
        start = getPosition();
        engine->stop();
        state = MidiPlayerState::PAUSED;
    }
}

void MidiPlayer::stop()
{
    engine->stop();
    start = 0.0;
    state = MidiPlayerState::STOPPED;
}

void MidiPlayer::seek(double seconds)
{
    start = java::Math::max(0.0, java::Math::min(duration, seconds));
    if (state == MidiPlayerState::PLAYING)
    {
        engine->play(start);
    }
    else if (start > 0.0)
    {
        state = MidiPlayerState::PAUSED;
    }
}

void MidiPlayer::update()
{
    if (state == MidiPlayerState::PLAYING && (!engine->isPlaying() || engine->getPosition() >= duration + TAIL))
    {
        stop();
    }
}

void MidiPlayer::dispose()
{
    stop();
}

int MidiPlayer::getVolume(int channel) const
{
    return volumes[channel];
}

void MidiPlayer::setVolume(int channel, int volume)
{
    volumes[channel] = volume;
    engine->setVolume(channel, volume);
}

int MidiPlayer::getPan(int channel) const
{
    return pans[channel];
}

void MidiPlayer::setPan(int channel, int pan)
{
    pans[channel] = pan;
    engine->setPan(channel, pan);
}

void MidiPlayer::setAudible(int channel, bool inAudible)
{
    audible[channel] = inAudible;
    engine->setAudible(channel, inAudible);
}

bool MidiPlayer::isAudible(int channel) const
{
    return audible[channel];
}
