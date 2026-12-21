#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentView.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisterText.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

namespace
{

constexpr int VOICES = 2;
/// The pixels between the boxes of the diagram, for the arrows
constexpr double ARROW_WIDTH = 46.0;
constexpr double NARROW_ARROW_WIDTH = 22.0;
/// The pixels over the boxes of the diagram, for the feedback, and under them, for a modulator that is heard
constexpr double FEEDBACK_HEIGHT = 26.0;
constexpr double BELOW_BOXES = 18.0;
const char *const FIELD_TITLES[] = {"Flags", "Attack, decay", "Sustain, release", "Waveform", "Scaling", "Level"};

} // namespace

constexpr double FmInstrumentView::PRESSED_SECONDS;
constexpr double FmInstrumentView::RELEASED_SECONDS;

FmInstrumentView::FmInstrumentView(const FmInstrumentBank &inBank, const java::String &inTitle)
    : InstrumentView(inTitle), bank(inBank), tab(0), selected(FmInstrumentPart::ofInstrument()), monitor()
{
}

int FmInstrumentView::getProgramCount() const
{
    return bank.getProgramCount();
}

int FmInstrumentView::getPercussionCount() const
{
    return bank.getPercussionCount();
}

int FmInstrumentView::getFirstPercussionKey() const
{
    return bank.getFirstPercussionKey();
}

bool FmInstrumentView::hasPercussion(int key) const
{
    return bank.hasPercussion(key);
}

java::String FmInstrumentView::getInstrumentName(int index) const
{
    return bank.getInstrument(index).getName();
}

const FmInstrument &FmInstrumentView::getInstrument() const
{
    return bank.getInstrument(getInstrumentIndex());
}

void FmInstrumentView::select(int instrument, const FmInstrumentPart &part)
{
    selectElement(instrument, part.getNumber());
}

void FmInstrumentView::showInstrument()
{
    tab = 0;
    monitor.stop();
}

void FmInstrumentView::showElement(int element)
{
    selected = FmInstrumentPart::ofNumber(element);
    if (selected.getVoice() != FmInstrumentPart::NONE)
    {
        setTab(selected.getVoice());
    }
}

int FmInstrumentView::getTabCount() const
{
    return VOICES;
}

java::String FmInstrumentView::getTabText(int index) const
{
    return java::String("Voice ") + java::String::valueOf(index + 1);
}

int FmInstrumentView::getTab() const
{
    return tab;
}

void FmInstrumentView::setTab(int inTab)
{
    if (inTab == tab)
    {
        return;
    }
    tab = inTab;
    // The envelopes of the other voice are not the ones of the note that plays
    monitor.stop();
}

bool FmInstrumentView::isTabPlayed(int index) const
{
    return index == 0 || getInstrument().isDoubleVoice();
}

const FmVoice &FmInstrumentView::getVoice() const
{
    return getInstrument().getVoice(tab);
}

bool FmInstrumentView::isVoicePlayed() const
{
    return isTabPlayed(tab);
}

void FmInstrumentView::startMonitor(int key)
{
    monitor.start(getInstrument(), tab, key);
}

void FmInstrumentView::releaseMonitor()
{
    monitor.release();
}

void FmInstrumentView::advanceMonitor(double seconds)
{
    monitor.advance(seconds);
}

bool FmInstrumentView::isMonitorActive() const
{
    return monitor.isActive();
}

double FmInstrumentView::getPitch() const
{
    return FmSynthesizer::pitchOf(getInstrument(), tab, getShownKey());
}

double FmInstrumentView::getArrowWidth() const
{
    return isNarrow() ? NARROW_ARROW_WIDTH : ARROW_WIDTH;
}

PianoRollBox FmInstrumentView::getColumnBox(FmInstrumentSection section) const
{
    const PianoRollBox area = getDiagramBox();
    const double column = java::Math::max(0.0, (area.getWidth() - 2.0 * getArrowWidth() - 4.0 * GAP) / 3.0);
    const int index = section == FmInstrumentSection::MODULATOR ? 0 : section == FmInstrumentSection::CARRIER ? 1 : 2;
    return boxOf(area.getX() + 2.0 * GAP + index * (column + getArrowWidth()), area.getY() + FEEDBACK_HEIGHT, column,
                 area.getHeight() - FEEDBACK_HEIGHT - BELOW_BOXES);
}

PianoRollBox FmInstrumentView::getFeedbackBox() const
{
    const PianoRollBox modulator = getColumnBox(FmInstrumentSection::MODULATOR);
    return boxOf(modulator.getX(), getDiagramBox().getY() + 4.0, modulator.getWidth() + getArrowWidth(),
                 FEEDBACK_HEIGHT - 8.0);
}

PianoRollBox FmInstrumentView::getWaveBox(FmInstrumentSection section) const
{
    const PianoRollBox column = getColumnBox(section);
    const double free = column.getHeight() - TITLE_HEIGHT - FmInstrumentPart::FIELDS * FIELD_HEIGHT - GAP;
    const double part = section == FmInstrumentSection::VOICE ? free : 0.5 * (free - GAP);
    return boxOf(column.getX() + GAP, column.getY() + TITLE_HEIGHT, column.getWidth() - 2.0 * GAP, part);
}

PianoRollBox FmInstrumentView::getEnvelopeBox(FmInstrumentSection section) const
{
    const PianoRollBox above = getWaveBox(section);
    return boxOf(above.getX(), above.getBottom() + GAP, above.getWidth(), above.getHeight());
}

PianoRollBox FmInstrumentView::getFieldBox(FmInstrumentSection section, int field) const
{
    const PianoRollBox column = getColumnBox(section);
    return PianoRollBox(column.getX() + 2.0,
                        column.getBottom() - 2.0 - (FmInstrumentPart::FIELDS - field) * FIELD_HEIGHT,
                        java::Math::max(0.0, column.getWidth() - 4.0), FIELD_HEIGHT);
}

PianoRollBox FmInstrumentView::getKeyOffsetBox() const
{
    return getFieldBox(FmInstrumentSection::VOICE, 1);
}

int FmInstrumentView::findElement(double x, double y) const
{
    FmInstrumentPart element = FmInstrumentPart::ofInstrument();
    if (getFeedbackBox().contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::FEEDBACK, tab, FmInstrumentPart::NONE);
    }
    else if (getKeyOffsetBox().contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::KEY_OFFSET, tab, FmInstrumentPart::NONE);
    }
    else if (getColumnBox(FmInstrumentSection::VOICE).contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::VOICE, tab, FmInstrumentPart::NONE);
    }
    else if (getColumnBox(FmInstrumentSection::MODULATOR).contains(x, y))
    {
        element = FmInstrumentPart(FmInstrumentSection::MODULATOR, tab,
                                   findField(FmInstrumentSection::MODULATOR, x, y));
    }
    else if (getColumnBox(FmInstrumentSection::CARRIER).contains(x, y))
    {
        element =
            FmInstrumentPart(FmInstrumentSection::CARRIER, tab, findField(FmInstrumentSection::CARRIER, x, y));
    }
    return element.getNumber();
}

int FmInstrumentView::findField(FmInstrumentSection section, double x, double y) const
{
    for (int i = 0; i < FmInstrumentPart::FIELDS; i++)
    {
        if (getFieldBox(section, i).contains(x, y))
        {
            return i;
        }
    }
    return FmInstrumentPart::NONE;
}

java::String FmInstrumentView::getFieldTitle(int field)
{
    return FIELD_TITLES[field];
}

int FmInstrumentView::registerOf(FmInstrumentSection section, int field) const
{
    const FmOperator &source =
        section == FmInstrumentSection::MODULATOR ? getVoice().getModulator() : getVoice().getCarrier();
    switch (field)
    {
    case FmInstrumentPart::TREMOLO_VIBRATO:
        return OplRegisters::flagsOf(source);
    case FmInstrumentPart::ATTACK_DECAY:
        return OplRegisters::attackAndDecayOf(source);
    case FmInstrumentPart::SUSTAIN_RELEASE:
        return OplRegisters::sustainAndReleaseOf(source);
    case FmInstrumentPart::WAVEFORM:
        return OplRegisters::waveformOf(source);
    default:
        return OplRegisters::levelsOf(source);
    }
}

java::String FmInstrumentView::getFieldText(FmInstrumentSection section, int field) const
{
    const int value = registerOf(section, field);
    switch (field)
    {
    case FmInstrumentPart::TREMOLO_VIBRATO:
        return OplRegisterText::describeFlags(value);
    case FmInstrumentPart::ATTACK_DECAY:
        return OplRegisterText::describeAttackAndDecay(value);
    case FmInstrumentPart::SUSTAIN_RELEASE:
        return OplRegisterText::describeSustainAndRelease(value);
    case FmInstrumentPart::WAVEFORM:
        return OplRegisterText::describeWaveform(value);
    case FmInstrumentPart::SCALE:
        return OplRegisterText::describeScaling(value);
    default:
        return OplRegisterText::describeLevel(value);
    }
}

java::String FmInstrumentView::getSoundText(int line) const
{
    const FmInstrument &shown = getInstrument();
    const double pitch = getPitch();
    switch (line)
    {
    case 0:
        return GeneralMidi::getNoteName(getShownKey()) + " sounds " +
               GeneralMidi::getNoteName(static_cast<int>(java::Math::round(pitch))) + ", " +
               java::String::valueOf(java::Math::round(FmSynthesizer::frequencyOf(pitch))) + " Hz";
    case 1:
        return java::String("Key ") + (getVoice().getKeyOffset() < 0 ? "" : "+") +
               java::String::valueOf(getVoice().getKeyOffset()) + " semitones";
    case 2:
        return shown.hasFixedKey() ? "Every key plays " + GeneralMidi::getNoteName(shown.getFixedKey())
                                   : java::String("");
    case 3:
        if (!shown.isDoubleVoice())
        {
            return tab == 0 ? "" : "This voice is not played";
        }
        // As Java, which rounds the halves up
        return java::String("Voice 2 at ") +
               java::String::valueOf(static_cast<long>(java::Math::floor(100.0 * shown.getDetune() + 0.5))) + " cents";
    default:
        return "";
    }
}

java::String FmInstrumentView::describeElement(int number) const
{
    const FmInstrumentPart element = FmInstrumentPart::ofNumber(number);
    const int connection = OplRegisters::connectionOf(getVoice());
    java::String text;
    switch (element.getSection())
    {
    case FmInstrumentSection::FEEDBACK:
        return OplRegisterText::withByte(connection, OplRegisterText::describeConnection(connection));
    case FmInstrumentSection::KEY_OFFSET:
        return "The semitones from the key of the note to the one that sounds";
    case FmInstrumentSection::VOICE:
        return getVoice().isAdditive() ? "The sum of both operators"
                                       : "The carrier, with its phase moved by the modulator";
    default:
        text = element.getSection() == FmInstrumentSection::MODULATOR ? "Modulator" : "Carrier";
        if (element.getField() == FmInstrumentPart::NONE)
        {
            return text + ": its wave, and its envelope with the key pressed for a second";
        }
        return text + ", " + getFieldTitle(element.getField()).toLowerCase() + " " +
               OplRegisterText::withByte(registerOf(element.getSection(), element.getField()),
                                         getFieldText(element.getSection(), element.getField()));
    }
}
