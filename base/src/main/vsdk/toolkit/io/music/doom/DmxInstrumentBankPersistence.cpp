#include "java/io/IOException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisterText.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

namespace
{

const char *const HEADER = "#OPL_II#";

} // namespace

constexpr int DmxInstrumentBankPersistence::HEADER_SIZE;
constexpr int DmxInstrumentBankPersistence::INSTRUMENT_SIZE;
constexpr int DmxInstrumentBankPersistence::NAME_SIZE;
constexpr int DmxInstrumentBankPersistence::PERCUSSIONS;
constexpr int DmxInstrumentBankPersistence::OCTAVE_OF_DMX;
constexpr int DmxInstrumentBankPersistence::CENTERED_TUNING;
constexpr double DmxInstrumentBankPersistence::TUNING_STEPS;
constexpr int DmxInstrumentBankPersistence::FIXED_NOTE;
constexpr int DmxInstrumentBankPersistence::DOUBLE_VOICE;
constexpr int DmxInstrumentBankPersistence::VOICES;
constexpr int DmxInstrumentBankPersistence::PERCUSSION_NOTE;
constexpr int DmxInstrumentBankPersistence::SCALING_BITS;
constexpr int DmxInstrumentBankPersistence::INSTRUMENTS;
constexpr int DmxInstrumentBankPersistence::NAMES_POSITION;
constexpr const char *DmxInstrumentBankPersistence::BANK_TYPE;
constexpr const char *DmxInstrumentBankPersistence::INSTRUMENTS_TYPE;
constexpr const char *DmxInstrumentBankPersistence::INSTRUMENT_TYPE;
constexpr const char *DmxInstrumentBankPersistence::VOICES_TYPE;
constexpr const char *DmxInstrumentBankPersistence::VOICE_TYPE;
constexpr const char *DmxInstrumentBankPersistence::OPERATOR_TYPE;
constexpr const char *DmxInstrumentBankPersistence::NAMES_TYPE;
constexpr const char *DmxInstrumentBankPersistence::REGISTER_TYPE;
constexpr const char *DmxInstrumentBankPersistence::FIELD_TYPE;

void DmxInstrumentBankPersistence::check(int status)
{
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException("DmxInstrumentBankPersistence: can not read the lump");
    }
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstrumentBank(PersistenceElement &in, int length)
{
    if (length < HEADER_SIZE)
    {
        return nullptr;
    }
    long start = 0;
    check(in.position(&start));
    PersistenceLabel *label = in.startLabel(BANK_TYPE, "instrumentBank");
    FmInstrumentBank *bank = nullptr;
    try
    {
        bank = importInstrumentBankFields(in, length, start);
    }
    catch (...)
    {
        in.endLabel(label);
        throw;
    }
    in.endLabel(label);
    return bank;
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstrumentBankFields(PersistenceElement &in, int length,
                                                                           long start)
{
    java::String header;
    check(in.readFixedSizeAsciiString(HEADER_SIZE, &header));
    if (!header.equals(HEADER))
    {
        return nullptr;
    }
    if (length < NAMES_POSITION + INSTRUMENTS * NAME_SIZE)
    {
        throw java::IOException("DmxInstrumentBankPersistence: shorter than the instruments and their names");
    }
    // The names come last in the lump, and first here: the labels of the instruments have them
    check(in.seek(start + NAMES_POSITION));
    const java::ArrayList<java::String> names = importNames(in);
    check(in.seek(start + HEADER_SIZE));
    return importInstruments(in, names);
}

java::ArrayList<java::String> DmxInstrumentBankPersistence::importNames(PersistenceElement &in)
{
    java::ArrayList<java::String> names;
    PersistenceLabel *namesLabel = in.startLabel(NAMES_TYPE, "names");
    try
    {
        for (int i = 0; i < INSTRUMENTS; i++)
        {
            java::String instrumentName;
            check(in.readFixedSizeAsciiString(NAME_SIZE, &instrumentName));
            names.add(instrumentName);
        }
    }
    catch (...)
    {
        in.endLabel(namesLabel);
        throw;
    }
    in.endLabel(namesLabel);
    return names;
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstruments(PersistenceElement &in,
                                                                  const java::ArrayList<java::String> &names)
{
    java::ArrayList<FmInstrument> programs;
    java::ArrayList<FmInstrument> percussions;
    PersistenceLabel *instrumentsLabel = in.startLabel(INSTRUMENTS_TYPE, "instruments");
    try
    {
        for (int i = 0; i < INSTRUMENTS; i++)
        {
            const bool percussion = i >= GeneralMidi::PROGRAMS;
            const int percussionKey = percussion ? GeneralMidi::FIRST_PERCUSSION_KEY + i - GeneralMidi::PROGRAMS : -1;
            const FmInstrument instrument = importInstrument(in, names.get(i), percussionKey);
            (percussion ? percussions : programs).add(instrument);
        }
    }
    catch (...)
    {
        in.endLabel(instrumentsLabel);
        throw;
    }
    in.endLabel(instrumentsLabel);
    return new FmInstrumentBank(programs, percussions, GeneralMidi::FIRST_PERCUSSION_KEY);
}

FmInstrument DmxInstrumentBankPersistence::importInstrument(PersistenceElement &in, const java::String &name,
                                                            int percussionKey)
{
    PersistenceLabel *instrumentLabel = in.startLabel(INSTRUMENT_TYPE, "instrument");
    try
    {
        const FmInstrument instrument = importInstrumentFields(in, instrumentLabel, name, percussionKey);
        in.endLabel(instrumentLabel);
        return instrument;
    }
    catch (...)
    {
        in.endLabel(instrumentLabel);
        throw;
    }
}

FmInstrument DmxInstrumentBankPersistence::importInstrumentFields(PersistenceElement &in,
                                                                  PersistenceLabel *instrumentLabel,
                                                                  const java::String &name, int percussionKey)
{
    instrumentLabel->setText(percussionKey >= 0 ? name + ", percussion key " + java::String::valueOf(percussionKey)
                                                : name);
    PersistenceLabel *flagsLabel = in.startLabel(FIELD_TYPE, "flags");
    int flags = 0;
    check(in.readUInt16LE(&flags));
    flagsLabel->setText(describeFlags(flags));
    in.endLabel(flagsLabel);
    const bool noteFixed = (flags & FIXED_NOTE) != 0;
    const bool doubleVoice = (flags & DOUBLE_VOICE) != 0;

    PersistenceLabel *fineTuningLabel = in.startLabel(FIELD_TYPE, "fineTuning");
    int fineTuning = 0;
    check(in.readUInt8(&fineTuning));
    const double detune = (fineTuning - CENTERED_TUNING) / TUNING_STEPS;
    // As Java, which rounds the halves up
    const long cents = static_cast<long>(java::Math::floor(100.0 * detune + 0.5));
    fineTuningLabel->setText(java::String::valueOf(fineTuning) + ": " + java::String::valueOf(cents) +
                             " cents in the second voice");
    in.endLabel(fineTuningLabel);

    PersistenceLabel *fixedNoteLabel = in.startLabel(FIELD_TYPE, "fixedNote");
    int fixedNote = 0;
    check(in.readUInt8(&fixedNote));
    fixedNoteLabel->setText(java::String::valueOf(fixedNote) +
                            (noteFixed ? ": " + GeneralMidi::getNoteName(fixedNote) : java::String(": not used")));
    in.endLabel(fixedNoteLabel);

    java::ArrayList<FmVoice> voices;
    PersistenceLabel *voicesLabel = in.startLabel(VOICES_TYPE, "voices");
    try
    {
        for (int i = 0; i < VOICES; i++)
        {
            const FmVoice voice = importVoice(in, noteFixed, i == 0 || doubleVoice);
            voices.add(voice);
        }
    }
    catch (...)
    {
        in.endLabel(voicesLabel);
        throw;
    }
    in.endLabel(voicesLabel);
    int fixedKey = percussionKey >= 0 ? PERCUSSION_NOTE : FmInstrument::NO_FIXED_KEY;
    if (noteFixed)
    {
        fixedKey = fixedNote;
    }
    return FmInstrument(name, fixedKey, voices.get(0), voices.get(1), doubleVoice, detune);
}

java::String DmxInstrumentBankPersistence::describeFlags(int flags)
{
    return java::String::valueOf(flags) + ": " + ((flags & DOUBLE_VOICE) != 0 ? "two voices" : "one voice") +
           ((flags & FIXED_NOTE) != 0 ? ", fixed note" : "");
}

FmVoice DmxInstrumentBankPersistence::importVoice(PersistenceElement &in, bool fixedNote, bool played)
{
    PersistenceLabel *voiceLabel = in.startLabel(VOICE_TYPE, "voice");
    voiceLabel->setText(played ? "played" : "not played");
    try
    {
        const FmVoice voice = importVoiceFields(in, fixedNote);
        in.endLabel(voiceLabel);
        return voice;
    }
    catch (...)
    {
        in.endLabel(voiceLabel);
        throw;
    }
}

FmVoice DmxInstrumentBankPersistence::importVoiceFields(PersistenceElement &in, bool fixedNote)
{
    const FmOperator modulator = importOperator(in, "modulator", true);

    PersistenceLabel *feedbackLabel = in.startLabel(REGISTER_TYPE, "feedback");
    int feedback = 0;
    check(in.readUInt8(&feedback));
    feedbackLabel->setText(OplRegisterText::withByte(feedback, OplRegisterText::describeConnection(feedback)));
    in.endLabel(feedbackLabel);

    const FmOperator carrier = importOperator(in, "carrier", false);
    int unused = 0;
    check(in.readUInt8(&unused));

    PersistenceLabel *noteOffsetLabel = in.startLabel(FIELD_TYPE, "noteOffset");
    int noteOffset = 0;
    check(in.readInt16LE(&noteOffset));
    noteOffsetLabel->setText(java::String::valueOf(noteOffset) +
                             (fixedNote ? ": not used, the note is fixed" : " semitones"));
    in.endLabel(noteOffsetLabel);
    return OplRegisters::voiceOf(modulator, carrier, feedback, (fixedNote ? 0 : noteOffset) + OCTAVE_OF_DMX);
}

FmOperator DmxInstrumentBankPersistence::importOperator(PersistenceElement &in, const char *name, bool hasLevel)
{
    PersistenceLabel *operatorLabel = in.startLabel(OPERATOR_TYPE, name);
    try
    {
        const FmOperator data = importOperatorFields(in, hasLevel);
        in.endLabel(operatorLabel);
        return data;
    }
    catch (...)
    {
        in.endLabel(operatorLabel);
        throw;
    }
}

FmOperator DmxInstrumentBankPersistence::importOperatorFields(PersistenceElement &in, bool hasLevel)
{
    PersistenceLabel *flagsLabel = in.startLabel(REGISTER_TYPE, "tremoloVibrato");
    int tremoloVibrato = 0;
    check(in.readUInt8(&tremoloVibrato));
    flagsLabel->setText(OplRegisterText::withByte(tremoloVibrato, OplRegisterText::describeFlags(tremoloVibrato)));
    in.endLabel(flagsLabel);

    PersistenceLabel *attackLabel = in.startLabel(REGISTER_TYPE, "attackDecay");
    int attackDecay = 0;
    check(in.readUInt8(&attackDecay));
    attackLabel->setText(OplRegisterText::withByte(attackDecay, OplRegisterText::describeAttackAndDecay(attackDecay)));
    in.endLabel(attackLabel);

    PersistenceLabel *sustainLabel = in.startLabel(REGISTER_TYPE, "sustainRelease");
    int sustainRelease = 0;
    check(in.readUInt8(&sustainRelease));
    sustainLabel->setText(
        OplRegisterText::withByte(sustainRelease, OplRegisterText::describeSustainAndRelease(sustainRelease)));
    in.endLabel(sustainLabel);

    PersistenceLabel *waveformLabel = in.startLabel(REGISTER_TYPE, "waveform");
    int waveform = 0;
    check(in.readUInt8(&waveform));
    waveformLabel->setText(OplRegisterText::withByte(waveform, OplRegisterText::describeWaveform(waveform)));
    in.endLabel(waveformLabel);

    PersistenceLabel *scaleLabel = in.startLabel(REGISTER_TYPE, "scale");
    int scale = 0;
    check(in.readUInt8(&scale));
    scaleLabel->setText(OplRegisterText::withByte(scale, OplRegisterText::describeScaling(scale)));
    in.endLabel(scaleLabel);

    PersistenceLabel *levelLabel = in.startLabel(REGISTER_TYPE, "level");
    int level = 0;
    check(in.readUInt8(&level));
    levelLabel->setText(
        OplRegisterText::withByte(level, OplRegisterText::describeLevel(level) + (hasLevel ? "" : ", not used")));
    in.endLabel(levelLabel);
    return OplRegisters::operatorOf(tremoloVibrato, (scale & SCALING_BITS) | (hasLevel ? level & ~SCALING_BITS : 0),
                                    attackDecay, sustainRelease, waveform);
}
