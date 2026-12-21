#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/MidiOutputPort.h"
#include "vsdk/toolkit/media/music/MidiPortSynthesizer.h"

namespace
{

constexpr int NOT_GIVEN = -1;
constexpr int BITS_OF_A_NUMBER = 7;

} // namespace

MidiPortSynthesizer::MidiPortSynthesizer(MidiOutputPort &inPort) : port(inPort)
{
    for (int i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        audible[i] = true;
        used[i] = false;
    }
    sampleRate = 44100.0;
    origin = 0.0;
    started = false;
    frames = 0;
    forgetValues();
}

void MidiPortSynthesizer::forgetValues()
{
    for (int i = 0; i < GeneralMidi::CHANNELS * (GeneralMidi::LAST_VALUE + 1); i++)
    {
        controllers[i] = NOT_GIVEN;
    }
    for (int i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        programs[i] = 0;
        bends[i] = GeneralMidi::CENTERED_BEND;
        controllers[indexOf(i, MidiEventControllerUtil::getNumber(MidiEventController::VOLUME))] =
            GeneralMidi::DEFAULT_VOLUME;
        controllers[indexOf(i, MidiEventControllerUtil::getNumber(MidiEventController::PAN))] =
            GeneralMidi::CENTERED_PAN;
        pending[i] = true;
    }
}

int MidiPortSynthesizer::indexOf(int channel, int controller)
{
    return channel * (GeneralMidi::LAST_VALUE + 1) + controller;
}

void MidiPortSynthesizer::reset(int inSampleRate)
{
    for (int i = 0; i < GeneralMidi::CHANNELS; i++)
    {
        if (used[i])
        {
            sendController(i, MidiEventControllerUtil::getNumber(MidiEventController::ALL_NOTES_OFF), 0);
            sendController(i, MidiEventControllerUtil::getNumber(MidiEventController::ALL_SOUNDS_OFF), 0);
            used[i] = false;
        }
    }
    sampleRate = inSampleRate;
    started = false;
    frames = 0;
    forgetValues();
}

double MidiPortSynthesizer::timeOfTheNextFrame()
{
    const double now = port.getTime();
    const double seconds = frames / sampleRate;
    if (!started || origin + seconds < now)
    {
        origin = now - seconds;
        started = true;
    }
    return origin + seconds;
}

void MidiPortSynthesizer::sendController(int channel, int controller, int value)
{
    sendMessage(MidiEventCommand::CONTROL_CHANGE, channel, controller, value);
}

void MidiPortSynthesizer::sendMessage(MidiEventCommand command, int channel, int first, int second)
{
    const int length = 1 + MidiEventCommandUtil::getNumberCount(command);
    unsigned char message[3];
    message[0] = static_cast<unsigned char>(MidiEventCommandUtil::getStatus(command) | channel);
    message[1] = static_cast<unsigned char>(first);
    if (length > 2)
    {
        message[2] = static_cast<unsigned char>(second);
    }
    port.send(message, length, timeOfTheNextFrame());
}

void MidiPortSynthesizer::sendVolume(int channel)
{
    const int volume = MidiEventControllerUtil::getNumber(MidiEventController::VOLUME);
    sendController(channel, volume, audible[channel] ? controllers[indexOf(channel, volume)] : 0);
}

void MidiPortSynthesizer::sendBend(int channel)
{
    sendMessage(MidiEventCommand::PITCH_BEND, channel, bends[channel] & GeneralMidi::LAST_VALUE,
                bends[channel] >> BITS_OF_A_NUMBER);
}

void MidiPortSynthesizer::sendPendingValues(int channel)
{
    if (!pending[channel])
    {
        return;
    }
    pending[channel] = false;
    used[channel] = true;
    sendController(channel, MidiEventControllerUtil::getNumber(MidiEventController::RESET_ALL), 0);
    for (int i = 0; i <= GeneralMidi::LAST_VALUE; i++)
    {
        const int value = controllers[indexOf(channel, i)];
        if (value != NOT_GIVEN && i != MidiEventControllerUtil::getNumber(MidiEventController::VOLUME))
        {
            sendController(channel, i, value);
        }
    }
    sendVolume(channel);
    // After the banks of instruments, which are controllers
    sendMessage(MidiEventCommand::PROGRAM_CHANGE, channel, programs[channel], 0);
    sendBend(channel);
}

void MidiPortSynthesizer::processEvent(const MidiEvent &event)
{
    if (!event.isOfChannel())
    {
        return;
    }
    const int channel = event.getChannel();
    switch (event.getCommand())
    {
    case MidiEventCommand::PROGRAM_CHANGE:
        programs[channel] = event.getData(0);
        if (!pending[channel])
        {
            sendMessage(MidiEventCommand::PROGRAM_CHANGE, channel, programs[channel], 0);
        }
        break;
    case MidiEventCommand::PITCH_BEND:
        bends[channel] = event.getBend();
        if (!pending[channel])
        {
            sendBend(channel);
        }
        break;
    case MidiEventCommand::CONTROL_CHANGE:
        changeController(channel, event);
        break;
    default:
        sendPendingValues(channel);
        sendMessage(event.getCommand(), channel, event.getData(0), event.getDataCount() > 1 ? event.getData(1) : 0);
        break;
    }
}

void MidiPortSynthesizer::changeController(int channel, const MidiEvent &event)
{
    const int number = event.getData(0);
    // The last ones are orders to the channel, and not values that it keeps
    if (number < MidiEventControllerUtil::getNumber(MidiEventController::ALL_SOUNDS_OFF))
    {
        controllers[indexOf(channel, number)] = event.getData(1);
    }
    if (pending[channel])
    {
        return;
    }
    if (event.getController() == MidiEventController::VOLUME)
    {
        sendVolume(channel);
    }
    else
    {
        sendController(channel, number, event.getData(1));
    }
}

void MidiPortSynthesizer::setChannelAudible(int channel, bool inAudible)
{
    if (audible[channel] == inAudible)
    {
        return;
    }
    audible[channel] = inAudible;
    if (!pending[channel])
    {
        sendVolume(channel);
    }
}

void MidiPortSynthesizer::render(short *samples, int firstFrame, int inFrames)
{
    timeOfTheNextFrame();
    for (int i = 2 * firstFrame; i < 2 * (firstFrame + inFrames); i++)
    {
        samples[i] = 0;
    }
    frames += inFrames;
}
