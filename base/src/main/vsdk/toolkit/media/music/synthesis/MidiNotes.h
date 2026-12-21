#ifndef __VSDK_MIDI_NOTES__
#define __VSDK_MIDI_NOTES__

#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"

class MidiEvent;
class PlayedVoice;

/**
Plays the messages of the 16 channels of MIDI with the voices of a synthesizer. It keeps the program, the controllers
and the bend of each channel, and chooses which voice plays each note.

Which instrument plays a note is of each family of synthesizers (`FmNotes`, `SampledNotes`), and how a voice sounds, of
each synthesizer.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.MidiNotes`.
*/
class MidiNotes
{
  public:
    /// The decibels that leave a note in silence
    static constexpr double SILENCE = 96.0;

  protected:
    /// What `takeVoice` gives when the note has to do without the voice
    static constexpr int NO_VOICE = -1;

  private:
    int voiceCount;
    int programs[GeneralMidi::CHANNELS];
    int volumes[GeneralMidi::CHANNELS];
    int expressions[GeneralMidi::CHANNELS];
    int pans[GeneralMidi::CHANNELS];
    /// The bend of each channel, in semitones
    double bends[GeneralMidi::CHANNELS];
    bool audible[GeneralMidi::CHANNELS];
    int notesStarted;

    void changeController(int channel, MidiEventController controller, int value);

    void changePlaces(int channel);

    void changeLosses(int channel);

    /**
    The decibels that a velocity, and the volume and the expression of a channel,
    take from a note
    */
    double lossOf(int channel, int velocity) const;

    /**
    The voice that is missed the least: one without a note, or else the oldest one of the released notes, of the second
    voices of the instruments, or of all of them
    */
    int findVoice() const;

    static int worthOf(const PlayedVoice &voice);

    void releaseNotes(int channel, int key);

  protected:
    explicit MidiNotes(int inVoiceCount);

    /**
    A voice of the synthesizer, from 0 to its count
    */
    virtual PlayedVoice &getPlayedVoice(int index) const = 0;

    /**
    Plays a note with the instrument that the channel has for it, or does nothing when there is none: each voice of it
    is taken (`takeVoice`), started and settled (`settleVoice`)
    */
    virtual void startNote(int channel, int key, int velocity) = 0;

    /**
    A voice for a note, which is of the note from now on, or NO_VOICE: a note is heard without its second voice rather
    than another one lost
    */
    int takeVoice(int channel, int key, int velocity, bool second);

    /**
    Gives a voice that was started the volume and the place of its channel
    */
    void settleVoice(int index);

    int getProgram(int channel) const;

    double getBend(int channel) const;

  public:
    virtual ~MidiNotes();

    /**
    Silence, with the values of General MIDI; the channels that are not audible stay so
    */
    void reset();

    void setChannelAudible(int channel, bool inAudible);

    void processEvent(const MidiEvent &event);
};

inline int MidiNotes::getProgram(int channel) const
{
    return programs[channel];
}

inline double MidiNotes::getBend(int channel) const
{
    return bends[channel];
}

#endif
