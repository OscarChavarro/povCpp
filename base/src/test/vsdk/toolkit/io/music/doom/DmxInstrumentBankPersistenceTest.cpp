#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceEvent.h"
#include "vsdk/toolkit/io/PersistenceEventSink.h"
#include "vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

namespace
{

/**
The texts of the labels of a reader
*/
class LabelTexts : public PersistenceEventSink
{
  public:
    java::ArrayList<java::String> texts;

    void accept(const PersistenceEvent &event) override
    {
        if (event.operation == PERSISTENCE_OP_LABEL_END && event.hasValue)
        {
            texts.add(event.labelName + "=" + event.value);
        }
    }
};

} // namespace

/**
The tests of DmxInstrumentBankPersistence, with their helpers.
*/
class DmxInstrumentBankPersistenceTest : public ::testing::Test
{
  protected:
    static constexpr int COUNT = GeneralMidi::PROGRAMS + DmxInstrumentBankPersistence::PERCUSSIONS;

    /**
    A GENMIDI lump with a header: the instrument i has the flags i % 8, its fine tuning and its fixed note are i,
    the bytes of its voices count from i, the offset of the notes of its first voice is -i and its name is "I" and
    i; the lump has size bytes, or all of them when size is negative
    */
    static java::ArrayList<unsigned char> lumpOf(const char *header, int size);

    static FmInstrumentBank *read(const java::ArrayList<unsigned char> &bytes);
};

constexpr int DmxInstrumentBankPersistenceTest::COUNT;

java::ArrayList<unsigned char> DmxInstrumentBankPersistenceTest::lumpOf(const char *header, int size)
{
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < DmxInstrumentBankPersistence::HEADER_SIZE; i++)
    {
        bytes.add(static_cast<unsigned char>(header[i]));
    }
    for (int i = 0; i < COUNT; i++)
    {
        bytes.add(static_cast<unsigned char>(i % 8));
        bytes.add(0);
        bytes.add(static_cast<unsigned char>(i));
        bytes.add(static_cast<unsigned char>(i));
        for (int voice = 0; voice < 2; voice++)
        {
            for (int k = 0; k < 14; k++)
            {
                bytes.add(static_cast<unsigned char>((i + k) & 0xFF));
            }
            const int offset = voice == 0 ? -i : 0;
            bytes.add(static_cast<unsigned char>(offset & 0xFF));
            bytes.add(static_cast<unsigned char>((offset >> 8) & 0xFF));
        }
    }
    for (int i = 0; i < COUNT; i++)
    {
        const java::String name = java::String("I") + java::String::format("%d", i);
        for (int k = 0; k < DmxInstrumentBankPersistence::NAME_SIZE; k++)
        {
            bytes.add(static_cast<unsigned char>(k < name.length() ? name.charAt(k) : 0));
        }
    }
    while (size >= 0 && static_cast<int>(bytes.size()) > size)
    {
        bytes.remove(static_cast<long>(bytes.size()) - 1);
    }
    return bytes;
}

FmInstrumentBank *DmxInstrumentBankPersistenceTest::read(const java::ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    FmInstrumentBank *bank = nullptr;
    try
    {
        bank = DmxInstrumentBankPersistence::importInstrumentBank(*in, static_cast<int>(bytes.size()));
    }
    catch (const java::IOException &)
    {
        bank = nullptr;
    }
    delete in;
    return bank;
}

TEST_F(DmxInstrumentBankPersistenceTest, ReadsTheInstrumentsTheirVoicesAndTheirNames)
{
    // Arrange
    const java::ArrayList<unsigned char> bytes = lumpOf("#OPL_II#", -1);

    // Action
    FmInstrumentBank *bank = read(bytes);

    // Assert: the program 5, with a fixed note, the program 2, without it, and the percussion of the key 37 (the
    // instrument 130), which has none either
    ASSERT_NE(nullptr, bank);
    EXPECT_EQ(GeneralMidi::PROGRAMS, bank->getProgramCount());
    EXPECT_EQ(DmxInstrumentBankPersistence::PERCUSSIONS, bank->getPercussionCount());
    const FmInstrument &program = bank->getProgram(5);
    const FmVoice &voice = program.getFirstVoice();
    EXPECT_TRUE(program.hasFixedKey());
    EXPECT_TRUE(program.isDoubleVoice());
    EXPECT_EQ(5, program.getFixedKey());
    EXPECT_NEAR((5 - 128) / 64.0, program.getDetune(), 1.0e-9);
    EXPECT_EQ(5, OplRegisters::flagsOf(voice.getModulator()));
    EXPECT_EQ(6, OplRegisters::attackAndDecayOf(voice.getModulator()));
    EXPECT_EQ(7, OplRegisters::sustainAndReleaseOf(voice.getModulator()));
    EXPECT_EQ(0, OplRegisters::waveformOf(voice.getModulator()));
    EXPECT_EQ(10, OplRegisters::levelsOf(voice.getModulator()));
    EXPECT_EQ(11, OplRegisters::connectionOf(voice));
    EXPECT_EQ(0, OplRegisters::levelsOf(voice.getCarrier()));
    EXPECT_EQ(12, voice.getKeyOffset());
    EXPECT_STREQ("I5", program.getName().c_str());
    EXPECT_FALSE(bank->getProgram(2).hasFixedKey());
    EXPECT_FALSE(bank->getProgram(2).isDoubleVoice());
    EXPECT_EQ(10, bank->getProgram(2).getFirstVoice().getKeyOffset());
    EXPECT_EQ(12, bank->getProgram(2).getSecondVoice().getKeyOffset());
    EXPECT_TRUE(bank->hasPercussion(36));
    EXPECT_FALSE(bank->hasPercussion(34));
    EXPECT_FALSE(bank->hasPercussion(82));
    EXPECT_STREQ("I130", bank->getPercussion(37).getName().c_str());
    EXPECT_EQ(60, bank->getPercussion(37).getFixedKey());
    EXPECT_EQ(12 - 130, bank->getPercussion(37).getFirstVoice().getKeyOffset());
    delete bank;
}

TEST_F(DmxInstrumentBankPersistenceTest, DoesNotReadAnotherHeaderNorACutLump)
{
    // Arrange
    const java::ArrayList<unsigned char> other = lumpOf("#OPL_I#!", -1);
    const java::ArrayList<unsigned char> cut = lumpOf("#OPL_II#", static_cast<int>(lumpOf("#OPL_II#", -1).size()) - 1);

    // Action
    FmInstrumentBank *fromOther = read(other);
    FmInstrumentBank *fromCut = read(cut);

    // Assert
    EXPECT_EQ(nullptr, fromOther);
    EXPECT_EQ(nullptr, fromCut);
}

TEST_F(DmxInstrumentBankPersistenceTest, TellsWhatEachFieldIs)
{
    // Arrange
    const java::ArrayList<unsigned char> bytes = lumpOf("#OPL_II#", -1);
    LabelTexts labels;
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    MonitoredPersistenceElement *monitor = new MonitoredPersistenceElement(in, &labels);

    // Action
    delete DmxInstrumentBankPersistence::importInstrumentBank(*monitor, static_cast<int>(bytes.size()));

    // Assert: the instrument 0 has three fields, two voices of two operators of six registers with the feedback and
    // the offset, and the label of each voice and its own one
    const int count = 3 + 2 * (2 * 6 + 2) + 2 + 1;
    ASSERT_EQ(COUNT * count, static_cast<int>(labels.texts.size()));
    EXPECT_STREQ("flags=0: one voice", labels.texts.get(0).c_str());
    EXPECT_STREQ("fineTuning=0: -200 cents in the second voice", labels.texts.get(1).c_str());
    EXPECT_STREQ("fixedNote=0: not used", labels.texts.get(2).c_str());
    EXPECT_STREQ("tremoloVibrato=0x00: factor 0.5, not held", labels.texts.get(3).c_str());
    EXPECT_STREQ("level=0x05: -3.75 dB", labels.texts.get(8).c_str());
    EXPECT_STREQ("feedback=0x06: the modulator moves the carrier, feedback 3", labels.texts.get(9).c_str());
    EXPECT_STREQ("level=0x0C: -9 dB, not used", labels.texts.get(15).c_str());
    EXPECT_STREQ("noteOffset=0 semitones", labels.texts.get(16).c_str());
    EXPECT_STREQ("voice=played", labels.texts.get(17).c_str());
    EXPECT_STREQ("voice=not played", labels.texts.get(32).c_str());
    EXPECT_STREQ("instrument=I0", labels.texts.get(33).c_str());
    EXPECT_STREQ("flags=5: two voices, fixed note", labels.texts.get(5 * count).c_str());
    EXPECT_STREQ("instrument=I130, percussion key 37", labels.texts.get(131 * count - 1).c_str());
    delete monitor;
    delete in;
}
