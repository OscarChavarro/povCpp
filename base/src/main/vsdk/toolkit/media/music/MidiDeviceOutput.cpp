#include "vsdk/toolkit/media/music/MidiDeviceOutput.h"
#include "vsdk/toolkit/media/music/MidiEngine.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiSequencer.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/sound/SoundDevice.h"

MidiDeviceOutput::MidiDeviceOutput(const java::String &inName, MidiSynthesizer &inSynthesizer, SoundDevice &inDevice)
    : name(inName), synthesizer(inSynthesizer), device(inDevice)
{
}

MidiEngine *MidiDeviceOutput::createEngine(const MidiSequence &sequence)
{
    return new MidiSequencer(sequence, synthesizer, device);
}
