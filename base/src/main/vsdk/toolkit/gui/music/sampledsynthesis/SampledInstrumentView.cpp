#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/gui/music/sampledsynthesis/SampledInstrumentView.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegionText.h"
#include "vsdk/toolkit/media/music/synthesis/SampledVoiceMonitor.h"

namespace
{

constexpr double REGIONS_HEIGHT = 24.0;
/// The keys at the sides of the place of the regions
constexpr double LOWEST_KEY = 12.0;
constexpr double HIGHEST_KEY = 120.0;
constexpr double SMALLEST_REGION = 6.0;
const char *const COLUMN_TITLES[SampledInstrumentView::COLUMNS] = {"Recording", "Along the note", "Sound of the key"};
const char *const LINE_TITLES[SampledInstrumentView::COLUMNS][SampledInstrumentView::LINES] = {
    {"Recorded", "Samples", "Rate", "Loop", "Loop pitch"},
    {"Attack", "Held", "Release", "Tremolo", "Vibrato"},
    {"Key", "Speed", "Keys", "Scale", "Balance"}};
const SampledInstrumentSection LINE_SECTIONS[SampledInstrumentView::COLUMNS][SampledInstrumentView::LINES] = {
    {SampledInstrumentSection::ROOT, SampledInstrumentSection::SAMPLES, SampledInstrumentSection::RATE,
     SampledInstrumentSection::LOOP, SampledInstrumentSection::LOOP},
    {SampledInstrumentSection::ENVELOPE, SampledInstrumentSection::ENVELOPE, SampledInstrumentSection::ENVELOPE,
     SampledInstrumentSection::TREMOLO, SampledInstrumentSection::VIBRATO},
    {SampledInstrumentSection::REGION, SampledInstrumentSection::REGION, SampledInstrumentSection::KEYS,
     SampledInstrumentSection::SCALE, SampledInstrumentSection::BALANCE}};

} // namespace

constexpr int SampledInstrumentView::RECORDING;
constexpr int SampledInstrumentView::ENVELOPE;
constexpr int SampledInstrumentView::SOUND;
constexpr int SampledInstrumentView::COLUMNS;
constexpr int SampledInstrumentView::LINES;
constexpr double SampledInstrumentView::PRESSED_SECONDS;
constexpr double SampledInstrumentView::RELEASED_SECONDS;
constexpr double SampledInstrumentView::OSCILLATION_SECONDS;
constexpr double SampledInstrumentView::START_SECONDS;
constexpr double SampledInstrumentView::HEARD_SECONDS;

SampledInstrumentView::SampledInstrumentView(const SampledInstrumentMap &map, const java::String &inExtension,
                                             const java::String &inTitle)
    : InstrumentView(inTitle), bank(map), extension(inExtension), firstPercussionKey(0), percussionCount(0),
      regionIndex(0), selected(SampledInstrumentPart::ofInstrument()), monitor()
{
    for (int key = GeneralMidi::KEYS - 1; key >= 0; key--)
    {
        if (!map.getPercussionFile(key).isEmpty())
        {
            percussionCount = percussionCount == 0 ? 1 : firstPercussionKey - key + percussionCount;
            firstPercussionKey = key;
        }
    }
}

const java::String &SampledInstrumentView::getFile(int index) const
{
    return index < GeneralMidi::PROGRAMS
               ? bank.getMap().getProgramFile(index)
               : bank.getMap().getPercussionFile(firstPercussionKey + index - GeneralMidi::PROGRAMS);
}

int SampledInstrumentView::findInstrument(const java::String &file) const
{
    for (int i = 0; i < getInstrumentCount(); i++)
    {
        if (!file.isEmpty() && getFile(i).equalsIgnoreCase(file))
        {
            return i;
        }
    }
    return -1;
}

java::ArrayList<java::String> SampledInstrumentView::getMissingFiles() const
{
    java::ArrayList<java::String> files;
    addMissing(files, getFile(getInstrumentIndex()));
    for (int i = 0; isPercussion() && i < percussionCount; i++)
    {
        addMissing(files, getFile(GeneralMidi::PROGRAMS + i));
    }
    return files;
}

bool SampledInstrumentView::hasFile(const java::ArrayList<java::String> &files, const java::String &file)
{
    for (int i = 0; i < files.size(); i++)
    {
        if (files.get(i).equals(file))
        {
            return true;
        }
    }
    return false;
}

void SampledInstrumentView::addMissing(java::ArrayList<java::String> &files, const java::String &file) const
{
    if (!file.isEmpty() && !bank.hasFile(file) && !hasFile(refusedFiles, file) && !hasFile(files, file))
    {
        files.add(file);
    }
}

void SampledInstrumentView::addInstrument(const java::String &file, SampledInstrument *instrument)
{
    if (bank.hasFile(file))
    {
        delete instrument;
        return;
    }
    bank.addInstrument(file, instrument);
    if (getInstrument() == instrument)
    {
        regionIndex = instrument->getRegionIndexOfKey(getShownKey());
    }
}

void SampledInstrumentView::refuseFile(const java::String &file)
{
    refusedFiles.add(file);
}

int SampledInstrumentView::getProgramCount() const
{
    return GeneralMidi::PROGRAMS;
}

int SampledInstrumentView::getPercussionCount() const
{
    return percussionCount;
}

int SampledInstrumentView::getFirstPercussionKey() const
{
    return firstPercussionKey;
}

bool SampledInstrumentView::hasPercussion(int key) const
{
    return bank.getPercussion(key) != nullptr;
}

java::String SampledInstrumentView::getInstrumentName(int index) const
{
    const java::String &file = getFile(index);
    const java::String name =
        index < GeneralMidi::PROGRAMS
            ? GeneralMidi::getProgramName(index)
            : GeneralMidi::getPercussionName(firstPercussionKey + index - GeneralMidi::PROGRAMS);
    return file.isEmpty() ? java::String("-") : name.isEmpty() ? file : name;
}

java::String SampledInstrumentView::getInstrumentTitle() const
{
    const java::String &file = getFile(getInstrumentIndex());
    const SampledInstrument *shown = getInstrument();
    java::String text = InstrumentView::getInstrumentTitle();
    if (!file.isEmpty())
    {
        text = text + ": " + file + extension;
    }
    if (shown != nullptr)
    {
        text = text + ", " + java::String::valueOf(shown->getRegionCount()) +
               (shown->getRegionCount() == 1 ? " sound" : " sounds");
    }
    return text;
}

const SampledInstrument *SampledInstrumentView::getInstrument() const
{
    return isPercussion() ? bank.getPercussion(getPercussionKey()) : bank.getProgram(getInstrumentIndex());
}

java::String SampledInstrumentView::getMissingText() const
{
    const java::String &file = getFile(getInstrumentIndex());
    if (file.isEmpty())
    {
        return "No file plays this instrument";
    }
    return hasFile(refusedFiles, file) ? file + extension + " could not be read"
                                       : java::String("Reading ") + file + extension + "...";
}

bool SampledInstrumentView::hasSound(int key) const
{
    return InstrumentView::hasSound(key) && (isPercussion() || getInstrument() != nullptr);
}

void SampledInstrumentView::showInstrument()
{
    monitor.stop();
    const SampledInstrument *shown = getInstrument();
    regionIndex = shown == nullptr ? 0 : shown->getRegionIndexOfKey(getShownKey());
}

void SampledInstrumentView::select(int instrument, const SampledInstrumentPart &part)
{
    selectElement(instrument, part.getNumber());
}

void SampledInstrumentView::showElement(int element)
{
    selected = SampledInstrumentPart::ofNumber(element);
    const SampledInstrument *shown = getInstrument();
    const int region = selected.getRegion();
    if (shown == nullptr || region < 0 || region >= shown->getRegionCount() || region == regionIndex)
    {
        return;
    }
    regionIndex = region;
    monitor.stop();
    if (!isPercussion() && shown->getRegionIndexOfKey(getShownKey()) != region)
    {
        const SampledRegion &chosen = shown->getRegion(region);
        // As Java, which rounds the halves up
        const double root = java::Math::floor(chosen.getRootPitch() + 0.5);
        const double pitch = java::Math::max(java::Math::ceil(chosen.getLowPitch()),
                                             java::Math::min(java::Math::floor(chosen.getHighPitch()), root));
        setShownKey(static_cast<int>(java::Math::max(0.0, java::Math::min(GeneralMidi::KEYS - 1.0, pitch))));
    }
}

const SampledRegion *SampledInstrumentView::getRegion() const
{
    const SampledInstrument *shown = getInstrument();
    return shown == nullptr ? nullptr : &shown->getRegion(regionIndex);
}

int SampledInstrumentView::getTabCount() const
{
    return 0;
}

java::String SampledInstrumentView::getTabText(int /*tab*/) const
{
    return "";
}

int SampledInstrumentView::getTab() const
{
    return 0;
}

void SampledInstrumentView::setTab(int /*tab*/)
{
}

bool SampledInstrumentView::isTabPlayed(int /*tab*/) const
{
    return true;
}

void SampledInstrumentView::startMonitor(int key)
{
    const SampledInstrument *shown = getInstrument();
    if (shown == nullptr)
    {
        return;
    }
    const int played = shown->getRegionIndexOfKey(key);
    if (played != regionIndex)
    {
        regionIndex = played;
        selected = SampledInstrumentPart::ofInstrument();
    }
    monitor.start(*getRegion(), key, isPercussion());
}

void SampledInstrumentView::releaseMonitor()
{
    monitor.release();
}

void SampledInstrumentView::advanceMonitor(double seconds)
{
    monitor.advance(seconds);
}

bool SampledInstrumentView::isMonitorActive() const
{
    return monitor.isActive();
}

PianoRollBox SampledInstrumentView::getRegionsBox() const
{
    const PianoRollBox area = getDiagramBox();
    return boxOf(area.getX() + 2.0 * GAP, area.getY() + GAP, area.getWidth() - 4.0 * GAP, REGIONS_HEIGHT);
}

double SampledInstrumentView::getPitchX(double pitch) const
{
    const PianoRollBox box = getRegionsBox();
    const double place = (pitch - LOWEST_KEY) / (HIGHEST_KEY - LOWEST_KEY);
    return box.getX() + box.getWidth() * java::Math::max(0.0, java::Math::min(1.0, place));
}

PianoRollBox SampledInstrumentView::getRegionBox(int index) const
{
    const PianoRollBox box = getRegionsBox();
    const SampledRegion &region = getInstrument()->getRegion(index);
    const double right = java::Math::max(getPitchX(region.getHighPitch()), box.getX() + SMALLEST_REGION);
    const double left = java::Math::min(getPitchX(region.getLowPitch()), right - SMALLEST_REGION);
    return boxOf(left, box.getY(), right - left, box.getHeight());
}

PianoRollBox SampledInstrumentView::getColumnBox(int column) const
{
    const PianoRollBox area = getDiagramBox();
    const double top = getRegionsBox().getBottom() + GAP;
    const double columnWidth = java::Math::max(0.0, (area.getWidth() - (COLUMNS + 3.0) * GAP) / COLUMNS);
    return boxOf(area.getX() + 2.0 * GAP + column * (columnWidth + GAP), top, columnWidth,
                 area.getBottom() - top - GAP);
}

PianoRollBox SampledInstrumentView::getPlotsBox(int column) const
{
    const PianoRollBox box = getColumnBox(column);
    return boxOf(box.getX() + GAP, box.getY() + TITLE_HEIGHT, box.getWidth() - 2.0 * GAP,
                 box.getHeight() - TITLE_HEIGHT - LINES * FIELD_HEIGHT - GAP);
}

PianoRollBox SampledInstrumentView::getPlotBox(int column, int row) const
{
    const PianoRollBox plots = getPlotsBox(column);
    const double plotHeight = 0.5 * (plots.getHeight() - GAP);
    return boxOf(plots.getX(), plots.getY() + row * (plotHeight + GAP), plots.getWidth(), plotHeight);
}

PianoRollBox SampledInstrumentView::getSamplesBox() const
{
    return getPlotBox(RECORDING, 0);
}

PianoRollBox SampledInstrumentView::getLoopBox() const
{
    return getPlotBox(RECORDING, 1);
}

PianoRollBox SampledInstrumentView::getEnvelopeBox() const
{
    return getPlotBox(ENVELOPE, 0);
}

PianoRollBox SampledInstrumentView::getHalfBox(int half) const
{
    const PianoRollBox box = getPlotBox(ENVELOPE, 1);
    const double halfWidth = 0.5 * (box.getWidth() - GAP);
    return boxOf(box.getX() + half * (halfWidth + GAP), box.getY(), halfWidth, box.getHeight());
}

PianoRollBox SampledInstrumentView::getTremoloBox() const
{
    return getHalfBox(0);
}

PianoRollBox SampledInstrumentView::getVibratoBox() const
{
    return getHalfBox(1);
}

PianoRollBox SampledInstrumentView::getHeardBox() const
{
    return getPlotsBox(SOUND);
}

PianoRollBox SampledInstrumentView::getLineBox(int column, int line) const
{
    const PianoRollBox box = getColumnBox(column);
    return boxOf(box.getX() + 2.0, box.getBottom() - 2.0 - (LINES - line) * FIELD_HEIGHT, box.getWidth() - 4.0,
                 FIELD_HEIGHT);
}

int SampledInstrumentView::findElement(double x, double y) const
{
    const SampledInstrument *shown = getInstrument();
    if (shown == nullptr)
    {
        return WHOLE_INSTRUMENT;
    }
    for (int i = 0; i < shown->getRegionCount(); i++)
    {
        if (getRegionBox(i).contains(x, y))
        {
            return SampledInstrumentPart(SampledInstrumentSection::REGION, i).getNumber();
        }
    }
    for (int column = 0; column < COLUMNS; column++)
    {
        if (getColumnBox(column).contains(x, y))
        {
            return SampledInstrumentPart(findSection(column, x, y), regionIndex).getNumber();
        }
    }
    return WHOLE_INSTRUMENT;
}

SampledInstrumentSection SampledInstrumentView::findSection(int column, double x, double y) const
{
    for (int line = 0; line < LINES; line++)
    {
        if (getLineBox(column, line).contains(x, y))
        {
            return LINE_SECTIONS[column][line];
        }
    }
    if (getSamplesBox().contains(x, y))
    {
        return SampledInstrumentSection::SAMPLES;
    }
    if (getLoopBox().contains(x, y))
    {
        return SampledInstrumentSection::LOOP;
    }
    if (getEnvelopeBox().contains(x, y))
    {
        return SampledInstrumentSection::ENVELOPE;
    }
    if (getTremoloBox().contains(x, y))
    {
        return SampledInstrumentSection::TREMOLO;
    }
    return getVibratoBox().contains(x, y) ? SampledInstrumentSection::VIBRATO : SampledInstrumentSection::REGION;
}

java::String SampledInstrumentView::getColumnTitle(int column)
{
    return COLUMN_TITLES[column];
}

java::String SampledInstrumentView::getLineTitle(int column, int line)
{
    return LINE_TITLES[column][line];
}

SampledInstrumentSection SampledInstrumentView::getLineSection(int column, int line)
{
    return LINE_SECTIONS[column][line];
}

java::String SampledInstrumentView::getLineText(int column, int line) const
{
    const SampledRegion &region = *getRegion();
    return column == RECORDING  ? getRecordingText(region, line)
           : column == ENVELOPE ? getEnvelopeText(region, line)
                                : getSoundText(region, line);
}

java::String SampledInstrumentView::getRecordingText(const SampledRegion &region, int line)
{
    const double rate = region.getSampleRate();
    const int frames = static_cast<int>(region.getSamples().size());
    switch (line)
    {
    case 0:
        return SampledRegionText::describePitch(region.getRootPitch()) + ", " +
               SampledRegionText::describeFrequency(region.getRootPitch());
    case 1:
        return java::String::valueOf(frames) + ", " + SampledRegionText::describeTime(frames / rate);
    case 2:
        return java::String::valueOf(region.getSampleRate()) + " Hz";
    case 3:
        return !region.hasLoop() ? java::String("none: it is heard once")
                                 : SampledRegionText::describeNumber(region.getLoopStart(), 1) + " to " +
                                       SampledRegionText::describeNumber(region.getLoopEnd(), 1) +
                                       (region.isLoopedBothWays() ? ", both ways" : "");
    default:
        return !region.hasLoop() ? java::String("-")
                                 : java::String("each ") +
                                       SampledRegionText::describeNumber(1000.0 * region.getLoopLength() / rate, 1) +
                                       " ms";
    }
}

java::String SampledInstrumentView::getEnvelopeText(const SampledRegion &region, int line) const
{
    const SampledEnvelope &envelope = region.getEnvelope();
    switch (line)
    {
    case 0:
        return SampledRegionText::describeLoss(envelope.getLevel(0)) + " in " +
               SampledRegionText::describeTime(timeTo(envelope, SampledEnvelope::SILENCE, 0, 0));
    case 1:
        return !envelope.isHeld() ? java::String("no, it goes on")
                                  : java::String("at ") +
                                        SampledRegionText::describeLoss(
                                            envelope.getLevel(SampledEnvelope::HELD_LEVEL)) +
                                        " from " +
                                        SampledRegionText::describeTime(timeTo(envelope, SampledEnvelope::SILENCE, 0,
                                                                               SampledEnvelope::HELD_LEVEL));
    case 2:
        return !SampledVoiceMonitor::endsWithKey(region, isPercussion())
                   ? java::String("not heard: it plays to its end")
                   : java::String("silence in ") +
                         SampledRegionText::describeTime(
                             timeTo(envelope, envelope.getLevel(SampledEnvelope::HELD_LEVEL),
                                    SampledEnvelope::RELEASED_LEVEL, SampledEnvelope::LEVELS - 1));
    case 3:
        return SampledRegionText::describeOscillation(region.getTremolo(), false);
    default:
        return SampledRegionText::describeOscillation(region.getVibrato(), true);
    }
}

double SampledInstrumentView::timeTo(const SampledEnvelope &envelope, double loss, int firstLevel, int lastLevel)
{
    double from = loss;
    double seconds = 0.0;
    for (int i = firstLevel; i <= lastLevel; i++)
    {
        const double way = java::Math::abs(envelope.getLevel(i) - from);
        seconds += way == 0.0 || envelope.getSpeed(i) == 0.0 ? 0.0 : way / envelope.getSpeed(i);
        from = envelope.getLevel(i);
        if (firstLevel > 0 && from >= SampledEnvelope::UNHEARD)
        {
            break;
        }
    }
    return seconds;
}

java::String SampledInstrumentView::getSoundText(const SampledRegion &region, int line) const
{
    const int key = getShownKey();
    switch (line)
    {
    case 0:
        return GeneralMidi::getNoteName(key) + " sounds " + SampledRegionText::describePitch(region.pitchOf(key)) +
               ", " + SampledRegionText::describeFrequency(region.pitchOf(key));
    case 1:
        return SampledRegionText::describeNumber(SampledVoiceMonitor::speedOf(region, key) / region.getSampleRate(),
                                                 3) +
               " times the recording";
    case 2:
        return SampledRegionText::describePitch(region.getLowPitch()) + " to " +
               SampledRegionText::describePitch(region.getHighPitch());
    case 3:
        return SampledRegionText::describeScale(region.getScale());
    default:
        return SampledRegionText::describeBalance(region.getBalance());
    }
}

java::String SampledInstrumentView::describeElement(int number) const
{
    const SampledInstrumentPart element = SampledInstrumentPart::ofNumber(number);
    switch (element.getSection())
    {
    case SampledInstrumentSection::REGION:
        return java::String("Sound ") + java::String::valueOf(element.getRegion() + 1) + " of " +
               java::String::valueOf(getInstrument()->getRegionCount()) + ", recorded at " +
               SampledRegionText::describePitch(getInstrument()->getRegion(element.getRegion()).getRootPitch());
    case SampledInstrumentSection::ROOT:
        return "The pitch of the samples at their rate";
    case SampledInstrumentSection::SAMPLES:
        return "What was recorded, in samples of 16 bits";
    case SampledInstrumentSection::RATE:
        return "The samples of a second of the recording";
    case SampledInstrumentSection::LOOP:
        return getRegion()->hasLoop() ? "The end of the recording, played again and again while the note is heard"
                                      : "The start of the recording, which has no loop";
    case SampledInstrumentSection::ENVELOPE:
        return "The loudness with the key pressed, and after it is released";
    case SampledInstrumentSection::TREMOLO:
        return "A slow change of the loudness";
    case SampledInstrumentSection::VIBRATO:
        return "A slow change of the pitch";
    case SampledInstrumentSection::KEYS:
        return "The keys that play this sound";
    case SampledInstrumentSection::SCALE:
        return "How the pitch changes from a key to the next one";
    case SampledInstrumentSection::BALANCE:
        return "Where it is heard, from left to right";
    default:
        return "";
    }
}
