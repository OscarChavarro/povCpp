#ifndef __VSDK_MIDI_DEVICE_OUTPUT__
#define __VSDK_MIDI_DEVICE_OUTPUT__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/music/MidiOutput.h"

class MidiEngine;
class MidiSequence;
class MidiSynthesizer;
class SoundDevice;

/**
A `MidiOutput` made of a synthesizer, and the device that asks for its samples

C++ port of Java's `vsdk.toolkit.media.music.MidiDeviceOutput`.
C++ port note: the synthesizer and the device are not owned: they must live as
long as the output and its engines.
*/
class MidiDeviceOutput : public MidiOutput
{
  private:
    java::String name;
    MidiSynthesizer &synthesizer;
    SoundDevice &device;

  public:
    MidiDeviceOutput(const java::String &inName, MidiSynthesizer &inSynthesizer, SoundDevice &inDevice);

    java::String getName() const override;

    MidiEngine *createEngine(const MidiSequence &sequence) override;
};

inline java::String MidiDeviceOutput::getName() const
{
    return name;
}

#endif
