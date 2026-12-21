#ifndef __VSDK_DMX_INSTRUMENT_BANK_PERSISTENCE__
#define __VSDK_DMX_INSTRUMENT_BANK_PERSISTENCE__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

class FmInstrument;
class FmInstrumentBank;
class FmOperator;
class FmVoice;
class PersistenceElement;
class PersistenceLabel;

/**
Reads the instruments of the OPL music of DMX, the sound library of the Doom engine (the GENMIDI lump), as an
`FmInstrumentBank`: the header "#OPL_II#", the instruments of the 128 programs and of the 47 keys of the percussion, in
records of INSTRUMENT_SIZE bytes with little endian numbers, then their names, in records of NAME_SIZE characters.

What is of DMX stays here, and the bank has it already applied: DMX plays the notes an octave over MIDI, does not use
the level of the carriers, plays the key of PERCUSSION_NOTE in the percussion without a fixed note, and does not add
the offset of the voices to the fixed notes.

Each field is read on its own, inside the labels of its instrument, its voice and its operator, whose texts tell what
the registers say (`OplRegisterText`).

C++ port of Java's `vsdk.toolkit.io.music.doom.DmxInstrumentBankPersistence`.
*/
class DmxInstrumentBankPersistence
{
  public:
    static constexpr int HEADER_SIZE = 8;
    static constexpr int INSTRUMENT_SIZE = 36;
    static constexpr int NAME_SIZE = 32;
    static constexpr int PERCUSSIONS = GeneralMidi::LAST_PERCUSSION_KEY - GeneralMidi::FIRST_PERCUSSION_KEY + 1;
    /// The semitones from a note of DMX to the key of MIDI that sounds
    static constexpr int OCTAVE_OF_DMX = 12;
    /// The tuning of the second voice that is the same pitch as the first one, and its steps in a semitone
    static constexpr int CENTERED_TUNING = 128;
    static constexpr double TUNING_STEPS = 64.0;

  private:
    // The flags of the instruments that always play the same note, and of the ones that play their two voices
    static constexpr int FIXED_NOTE = 0x0001;
    static constexpr int DOUBLE_VOICE = 0x0004;
    static constexpr int VOICES = 2;
    static constexpr int PERCUSSION_NOTE = 60;
    /// The bits of the scaling of the level in the register that it shares with the level
    static constexpr int SCALING_BITS = 0xC0;
    static constexpr int INSTRUMENTS = GeneralMidi::PROGRAMS + PERCUSSIONS;
    static constexpr int NAMES_POSITION = HEADER_SIZE + INSTRUMENTS * INSTRUMENT_SIZE;
    static constexpr const char *BANK_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrumentBank";
    static constexpr const char *INSTRUMENTS_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrument[]";
    static constexpr const char *INSTRUMENT_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrument";
    static constexpr const char *VOICES_TYPE = "vsdk.toolkit.media.music.synthesis.FmVoice[]";
    static constexpr const char *VOICE_TYPE = "vsdk.toolkit.media.music.synthesis.FmVoice";
    static constexpr const char *OPERATOR_TYPE = "vsdk.toolkit.media.music.synthesis.FmOperator";
    static constexpr const char *NAMES_TYPE = "java.lang.String[]";
    static constexpr const char *REGISTER_TYPE = "oplRegister";
    static constexpr const char *FIELD_TYPE = "instrumentField";

    DmxInstrumentBankPersistence();

    static void check(int status);

    static FmInstrumentBank *importInstrumentBankFields(PersistenceElement &in, int length, long start);

    static java::ArrayList<java::String> importNames(PersistenceElement &in);

    static FmInstrumentBank *importInstruments(PersistenceElement &in, const java::ArrayList<java::String> &names);

    static FmInstrument importInstrument(PersistenceElement &in, const java::String &name, int percussionKey);

    /**
    The flags, the fine tuning, the fixed note and the two voices
    @param percussionKey the key that plays it in the channel of the percussion, or -1 for a program
    */
    static FmInstrument importInstrumentFields(PersistenceElement &in, PersistenceLabel *instrumentLabel,
                                               const java::String &name, int percussionKey);

    static java::String describeFlags(int flags);

    static FmVoice importVoice(PersistenceElement &in, bool fixedNote, bool played);

    /**
    The modulator, the register of the feedback, the carrier, a byte not used and the offset of the notes
    */
    static FmVoice importVoiceFields(PersistenceElement &in, bool fixedNote);

    static FmOperator importOperator(PersistenceElement &in, const char *name, bool hasLevel);

    /**
    An operator from its bytes: the register 0x20, the 0x60, the 0x80, the 0xE0, and the two parts of the 0x40, the
    scaling and the level
    @param hasLevel false for the carriers, whose level DMX does not use
    */
    static FmOperator importOperatorFields(PersistenceElement &in, bool hasLevel);

  public:
    /**
    The instruments of a lump, owned by the caller, or null when the lump does not start with the header. Throws
    java::IOException when the lump can not be read or is shorter than the instruments and their names.
    */
    static FmInstrumentBank *importInstrumentBank(PersistenceElement &in, int length);
};

#endif
