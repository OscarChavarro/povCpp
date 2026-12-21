#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/synthesis/MidiNotes.h"
#include "vsdk/toolkit/media/music/synthesis/PlayedVoice.h"

namespace
{

/// The decibels lost when a volume or a velocity is ten times lower
constexpr double DECIBELS_PER_DECADE = 40.0;

} // namespace

constexpr double MidiNotes::SILENCE;
constexpr int MidiNotes::NO_VOICE;

MidiNotes::MidiNotes(int inVoiceCount)
    : voiceCount(inVoiceCount), programs(), volumes(), expressions(), pans(), bends(), notesStarted(0)
{
    for (int i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        audible[i] = true;
    }
}

MidiNotes::~MidiNotes()
{
}

void MidiNotes::reset()
{
    notesStarted = 0;
    for (int i = 0; i < voiceCount; i++)
    {
        getPlayedVoice(i).release();
        getPlayedVoice(i).silence();
    }
    for (int i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        programs[i] = 0;
        volumes[i] = GeneralMidi::DEFAULT_VOLUME;
        expressions[i] = GeneralMidi::FULL_EXPRESSION;
        pans[i] = GeneralMidi::CENTERED_PAN;
        bends[i] = 0.0;
    }
}

void MidiNotes::setChannelAudible(int channel, bool inAudible)
{
    audible[channel] = inAudible;
    changePlaces(channel);
}

void MidiNotes::processEvent(const MidiEvent &event)
{
    const int channel = event.getChannel();
    if (event.isKeyPress())
    {
        releaseNotes(channel, event.getData(0));
        startNote(channel, event.getData(0), event.getData(1));
        notesStarted++;
        return;
    }
    if (event.isKeyRelease())
    {
        releaseNotes(channel, event.getData(0));
        return;
    }
    switch (event.getCommand())
    {
    case MidiEventCommand::PROGRAM_CHANGE:
        programs[channel] = event.getData(0);
        break;
    case MidiEventCommand::CONTROL_CHANGE:
        changeController(channel, event.getController(), event.getData(1));
        break;
    case MidiEventCommand::PITCH_BEND:
        bends[channel] = static_cast<double>(event.getBend() - GeneralMidi::CENTERED_BEND) * GeneralMidi::BEND_RANGE /
                         GeneralMidi::CENTERED_BEND;
        for (int i = 0; i < voiceCount; i++)
        {
            if (getPlayedVoice(i).isActive() && getPlayedVoice(i).getChannel() == channel)
            {
                getPlayedVoice(i).setBend(bends[channel]);
            }
        }
        break;
    default:
        break;
    }
}

void MidiNotes::changeController(int channel, MidiEventController controller, int value)
{
    switch (controller)
    {
    case MidiEventController::VOLUME:
        volumes[channel] = value;
        changeLosses(channel);
        break;
    case MidiEventController::EXPRESSION:
        expressions[channel] = value;
        changeLosses(channel);
        break;
    case MidiEventController::PAN:
        pans[channel] = value;
        changePlaces(channel);
        break;
    case MidiEventController::ALL_NOTES_OFF:
        for (int key = 0; key < GeneralMidi::KEYS; key++)
        {
            releaseNotes(channel, key);
        }
        break;
    case MidiEventController::ALL_SOUNDS_OFF:
        for (int i = 0; i < voiceCount; i++)
        {
            if (getPlayedVoice(i).getChannel() == channel)
            {
                getPlayedVoice(i).release();
                getPlayedVoice(i).silence();
            }
        }
        break;
    default:
        break;
    }
}

void MidiNotes::changePlaces(int channel)
{
    for (int i = 0; i < voiceCount; i++)
    {
        if (getPlayedVoice(i).isActive() && getPlayedVoice(i).getChannel() == channel)
        {
            getPlayedVoice(i).setPlace(pans[channel], audible[channel]);
        }
    }
}

void MidiNotes::changeLosses(int channel)
{
    for (int i = 0; i < voiceCount; i++)
    {
        if (getPlayedVoice(i).isActive() && getPlayedVoice(i).getChannel() == channel)
        {
            getPlayedVoice(i).setLoss(lossOf(channel, getPlayedVoice(i).getVelocity()));
        }
    }
}

double MidiNotes::lossOf(int channel, int velocity) const
{
    const double part = static_cast<double>(velocity) * volumes[channel] * expressions[channel] /
                        (GeneralMidi::LAST_VALUE * GeneralMidi::LAST_VALUE * GeneralMidi::LAST_VALUE);
    return part <= 0.0
               ? SILENCE
               : java::Math::min(SILENCE, -DECIBELS_PER_DECADE * java::Math::log10(part));
}

int MidiNotes::takeVoice(int channel, int key, int velocity, bool second)
{
    const int index = findVoice();
    PlayedVoice &voice = getPlayedVoice(index);
    if (second && voice.isActive() && !voice.isReleased() && !voice.isSecond())
    {
        return NO_VOICE;
    }
    voice.take(channel, key, velocity, notesStarted, second);
    return index;
}

void MidiNotes::settleVoice(int index)
{
    PlayedVoice &voice = getPlayedVoice(index);
    const int channel = voice.getChannel();
    voice.setLoss(lossOf(channel, voice.getVelocity()));
    voice.setPlace(pans[channel], audible[channel]);
}

int MidiNotes::findVoice() const
{
    int found = 0;
    for (int i = 1; i < voiceCount; i++)
    {
        const int better = worthOf(getPlayedVoice(i)) - worthOf(getPlayedVoice(found));
        if (better < 0 || (better == 0 && getPlayedVoice(i).getOrder() < getPlayedVoice(found).getOrder()))
        {
            found = i;
        }
    }
    return found;
}

int MidiNotes::worthOf(const PlayedVoice &voice)
{
    if (!voice.isActive())
    {
        return 0;
    }
    if (voice.isReleased())
    {
        return 1;
    }
    return voice.isSecond() ? 2 : 3;
}

void MidiNotes::releaseNotes(int channel, int key)
{
    for (int i = 0; i < voiceCount; i++)
    {
        PlayedVoice &voice = getPlayedVoice(i);
        if (voice.isActive() && !voice.isReleased() && voice.getChannel() == channel && voice.getKey() == key)
        {
            voice.release();
        }
    }
}
