#include "java/io/File.h"
#include "java/io/IOException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/music/GusPatchPersistence.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegionText.h"

const char *const GusPatchPersistence::EXTENSION = ".pat";

namespace
{

constexpr int SIGNATURE_SIZE = 12;
constexpr int IDENTIFIER_SIZE = 10;
constexpr int DESCRIPTION_SIZE = 60;
constexpr int INSTRUMENT_NAME_SIZE = 16;
constexpr int REGION_NAME_SIZE = 7;
constexpr int HEADER_RESERVED = 36;
constexpr int INSTRUMENT_RESERVED = 40;
constexpr int LAYER_RESERVED = 40;
constexpr int REGION_RESERVED = 36;
/// The bytes of the headers of the file, with the one of its instrument, of a layer and of a sound
constexpr int FILE_HEADER_SIZE = 192;
constexpr int LAYER_HEADER_SIZE = 47;
constexpr int REGION_HEADER_SIZE = 96;

/// The bits of the modes of a sound
constexpr int OF_16_BITS = 1;
constexpr int UNSIGNED_SAMPLES = 2;
constexpr int LOOPED = 4;
constexpr int LOOPED_BOTH_WAYS = 8;
constexpr int IN_REVERSE = 16;
constexpr int SUSTAINED = 32;
constexpr int WITH_ENVELOPE = 64;

constexpr int FRACTION_MASK = 0x0F;
constexpr double FRACTIONS = 16.0;
constexpr int CENTERED_BALANCE = 7;
constexpr int LAST_BALANCE = 15;
constexpr double SCALE_OF_ONE = 1024.0;

/// The chip changes a volume, of 4096 steps, 44100 times in a second, or 8, 64 or 512 times fewer
constexpr double CHIP_RATE = 44100.0;
constexpr double DECIBELS_OF_DOUBLE = 6.0206;
constexpr double STEPS_OF_DOUBLE = 256.0;
constexpr double OFFSETS_OF_DOUBLE = 16.0;
constexpr int LAST_OFFSET = 255;
constexpr int SPEED_MASK = 0x3F;
constexpr int RANGE_SHIFT = 6;
constexpr int BITS_OF_RANGE = 3;

/// The rates and the sweeps of Timidity, in a hertz and in a second
constexpr double OSCILLATION_UNITS = 38.0;
constexpr double LAST_DEPTH = 255.0;
/// The semitones of the deepest vibrato, and the part of the loudness of the deepest tremolo
constexpr double WHOLE_VIBRATO = 4.0;
constexpr double WHOLE_TREMOLO = 0.25;

/// The pitch of the A of 440 Hz, in thousandths of a hertz in the files
constexpr double REFERENCE_PITCH = 69.0;
constexpr double REFERENCE_FREQUENCY = 440000.0;
constexpr double KEYS_OF_OCTAVE = 12.0;

const char *const INSTRUMENT_TYPE = "vsdk.toolkit.media.music.synthesis.SampledInstrument";
const char *const REGIONS_TYPE = "vsdk.toolkit.media.music.synthesis.SampledRegion[]";
const char *const REGION_TYPE = "vsdk.toolkit.media.music.synthesis.SampledRegion";
const char *const ENVELOPE_TYPE = "vsdk.toolkit.media.music.synthesis.SampledEnvelope";
const char *const OSCILLATION_TYPE = "vsdk.toolkit.media.music.synthesis.SampledOscillation";
const char *const HEADER_TYPE = "gusPatchHeader";
const char *const INSTRUMENT_HEADER_TYPE = "gusInstrumentHeader";
const char *const LAYERS_TYPE = "gusLayer[]";
const char *const LAYER_TYPE = "gusLayer";
const char *const BYTES_TYPE = "uint8[]";
const char *const FIELD_TYPE = "gusField";

} // namespace

void GusPatchPersistence::check(int status)
{
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException("GusPatchPersistence: can not read the patch");
    }
}

SampledInstrument *GusPatchPersistence::importPatch(PersistenceElement &in, int length)
{
    PersistenceLabel *label = in.startLabel(INSTRUMENT_TYPE, "patch");
    try
    {
        java::String text;
        SampledInstrument *instrument = importFields(in, length, text);
        label->setText(text);
        in.endLabel(label);
        return instrument;
    }
    catch (...)
    {
        // It also ends the labels started inside it
        in.endLabel(label);
        throw;
    }
}

SampledInstrument *GusPatchPersistence::importFields(PersistenceElement &in, int length, java::String &text)
{
    if (length < FILE_HEADER_SIZE)
    {
        throw java::IOException("GusPatchPersistence: no header");
    }
    long start = 0;
    check(in.position(&start));
    const long end = start + length;
    importHeader(in);

    int instrumentNumber = 0;
    java::String name;
    unsigned int instrumentSize = 0;
    int layerCount = 0;
    PersistenceLabel *instrumentLabel = in.startLabel(INSTRUMENT_HEADER_TYPE, "instrument");
    check(in.readUInt16LE(&instrumentNumber));
    check(in.readFixedSizeAsciiString(INSTRUMENT_NAME_SIZE, &name));
    check(in.readUInt32LE(&instrumentSize));
    check(in.readUInt8(&layerCount));
    check(in.skip(INSTRUMENT_RESERVED));
    in.endLabel(instrumentLabel);

    java::ArrayList<SampledRegion> regions;
    PersistenceLabel *layersLabel = in.startLabel(LAYERS_TYPE, "layers");
    for (int i = 0; i < layerCount; i++)
    {
        PersistenceLabel *layerLabel = in.startLabel(LAYER_TYPE, "layer");
        long place = 0;
        check(in.position(&place));
        const int regionCount = importLayer(in, static_cast<int>(end - place), regions);
        layerLabel->setText(describeSounds(regionCount));
        in.endLabel(layerLabel);
    }
    in.endLabel(layersLabel);
    if (regions.size() == 0)
    {
        throw java::IOException("GusPatchPersistence: no sounds");
    }
    text = name + (name.isEmpty() ? "" : ", ") + describeSounds(static_cast<int>(regions.size()));
    return new SampledInstrument(name, regions);
}

void GusPatchPersistence::importHeader(PersistenceElement &in)
{
    java::String signature;
    java::String identifier;
    java::String description;
    int instrumentCount = 0;
    int voiceCount = 0;
    int channelCount = 0;
    int waveCount = 0;
    int masterVolume = 0;
    unsigned int dataSize = 0;
    PersistenceLabel *headerLabel = in.startLabel(HEADER_TYPE, "header");
    check(in.readFixedSizeAsciiString(SIGNATURE_SIZE, &signature));
    if (!signature.startsWith("GF1PATCH1"))
    {
        throw java::IOException("GusPatchPersistence: not a patch");
    }
    check(in.readFixedSizeAsciiString(IDENTIFIER_SIZE, &identifier));
    check(in.readFixedSizeAsciiString(DESCRIPTION_SIZE, &description));
    check(in.readUInt8(&instrumentCount));
    check(in.readUInt8(&voiceCount));
    check(in.readUInt8(&channelCount));
    check(in.readUInt16LE(&waveCount));
    check(in.readUInt16LE(&masterVolume));
    check(in.readUInt32LE(&dataSize));
    check(in.skip(HEADER_RESERVED));
    in.endLabel(headerLabel);
}

int GusPatchPersistence::importLayer(PersistenceElement &in, int room, java::ArrayList<SampledRegion> &regions)
{
    int duplicated = 0;
    int layerNumber = 0;
    unsigned int layerSize = 0;
    int regionCount = 0;
    if (room < LAYER_HEADER_SIZE)
    {
        throw java::IOException("GusPatchPersistence: a layer goes past the end");
    }
    long start = 0;
    check(in.position(&start));
    const long end = start + room;
    check(in.readUInt8(&duplicated));
    check(in.readUInt8(&layerNumber));
    check(in.readUInt32LE(&layerSize));
    check(in.readUInt8(&regionCount));
    check(in.skip(LAYER_RESERVED));

    PersistenceLabel *regionsLabel = in.startLabel(REGIONS_TYPE, "regions");
    for (int i = 0; i < regionCount; i++)
    {
        PersistenceLabel *regionLabel = in.startLabel(REGION_TYPE, "region");
        long place = 0;
        check(in.position(&place));
        const SampledRegion region = importRegion(in, static_cast<int>(end - place));
        regionLabel->setText(describeRegion(region));
        regions.add(region);
        in.endLabel(regionLabel);
    }
    in.endLabel(regionsLabel);
    return regionCount;
}

int GusPatchPersistence::importByte(PersistenceElement &in, const char *name, java::String (*describe)(int))
{
    int value = 0;
    PersistenceLabel *label = in.startLabel(FIELD_TYPE, name);
    check(in.readUInt8(&value));
    label->setText(java::String::valueOf(value) + ": " + describe(value));
    in.endLabel(label);
    return value;
}

int GusPatchPersistence::importShort(PersistenceElement &in, const char *name, java::String (*describe)(int))
{
    int value = 0;
    PersistenceLabel *label = in.startLabel(FIELD_TYPE, name);
    check(in.readUInt16LE(&value));
    label->setText(java::String::valueOf(value) + ": " + describe(value));
    in.endLabel(label);
    return value;
}

unsigned int GusPatchPersistence::importFrequency(PersistenceElement &in, const char *name)
{
    unsigned int frequency = 0;
    PersistenceLabel *label = in.startLabel(FIELD_TYPE, name);
    check(in.readUInt32LE(&frequency));
    label->setText(describeFrequency(frequency));
    in.endLabel(label);
    return frequency;
}

SampledRegion GusPatchPersistence::importRegion(PersistenceElement &in, int room)
{
    java::String regionName;
    unsigned int dataSize = 0;
    unsigned int loopStart = 0;
    unsigned int loopEnd = 0;
    int sampleRate = 0;
    int tuning = 0;
    if (room < REGION_HEADER_SIZE)
    {
        throw java::IOException("GusPatchPersistence: a sound goes past the end");
    }
    check(in.readFixedSizeAsciiString(REGION_NAME_SIZE, &regionName));
    const int loopFractions = importByte(in, "loopFractions", describeFractions);
    check(in.readUInt32LE(&dataSize));
    check(in.readUInt32LE(&loopStart));
    check(in.readUInt32LE(&loopEnd));
    check(in.readUInt16LE(&sampleRate));
    const unsigned int lowFrequency = importFrequency(in, "lowFrequency");
    const unsigned int highFrequency = importFrequency(in, "highFrequency");
    const unsigned int rootFrequency = importFrequency(in, "rootFrequency");
    check(in.readUInt16LE(&tuning));
    const int balance = importByte(in, "balance", describeBalance);
    const SampledEnvelope pointedEnvelope = importEnvelope(in);
    const SampledOscillation tremolo = importOscillation(in, "tremolo", WHOLE_TREMOLO);
    const SampledOscillation vibrato = importOscillation(in, "vibrato", WHOLE_VIBRATO);
    const int modes = importByte(in, "modes", describeModes);
    const int scaleKey = importShort(in, "scaleKey", describeScaleKey);
    const int scale = importShort(in, "scale", describeScale);
    check(in.skip(REGION_RESERVED));
    if (dataSize > static_cast<unsigned int>(room - REGION_HEADER_SIZE))
    {
        throw java::IOException("GusPatchPersistence: the samples go past the end");
    }
    if (sampleRate == 0 || rootFrequency == 0)
    {
        throw java::IOException("GusPatchPersistence: a sound without a rate or a pitch");
    }

    SampledRegion region(importSamples(in, static_cast<int>(dataSize), modes), sampleRate, pitchOf(rootFrequency));
    region.setPitches(pitchOf(lowFrequency), pitchOf(highFrequency));
    setLoop(region, loopStart, loopEnd, loopFractions, modes);
    region.setScale(scaleKey, scale / SCALE_OF_ONE);
    region.setBalance(balanceOf(balance));
    region.setEnvelope((modes & WITH_ENVELOPE) == 0 ? SampledEnvelope::flat()
                                                    : pointedEnvelope.withHold((modes & SUSTAINED) != 0));
    region.setTremolo(tremolo);
    region.setVibrato(vibrato);
    return region;
}

java::String GusPatchPersistence::describeRegion(const SampledRegion &region)
{
    return SampledRegionText::describePitch(region.getRootPitch()) + ", " +
           java::String::valueOf(region.getSampleRate()) + " Hz, " +
           SampledRegionText::describeTime(static_cast<double>(region.getSamples().size()) / region.getSampleRate());
}

java::String GusPatchPersistence::describeSounds(int count)
{
    return java::String::valueOf(count) + (count == 1 ? " sound" : " sounds");
}

java::String GusPatchPersistence::describeFractions(int fractions)
{
    return java::String::valueOf(fractions & FRACTION_MASK) + "/16 and " +
           java::String::valueOf((fractions >> 4) & FRACTION_MASK) + "/16 of a frame";
}

java::String GusPatchPersistence::describeFrequency(unsigned int frequency)
{
    const java::String number = java::String::valueOf(frequency);
    return frequency == 0 ? number
                          : number + ": " + SampledRegionText::describeNumber(frequency / 1000.0, 1) + " Hz, " +
                                SampledRegionText::describePitch(pitchOf(frequency));
}

java::String GusPatchPersistence::describeBalance(int balance)
{
    return SampledRegionText::describeBalance(balanceOf(balance));
}

java::String GusPatchPersistence::describeModes(int modes)
{
    java::String text = (modes & OF_16_BITS) != 0 ? "16 bits" : "8 bits";
    if ((modes & UNSIGNED_SAMPLES) != 0)
    {
        text = text + " without a sign";
    }
    if ((modes & LOOPED) != 0)
    {
        text = text + ((modes & LOOPED_BOTH_WAYS) != 0 ? ", loop of both ways" : ", loop");
    }
    if ((modes & IN_REVERSE) != 0)
    {
        text = text + ", in reverse";
    }
    if ((modes & WITH_ENVELOPE) != 0)
    {
        text = text + ", envelope";
    }
    if ((modes & SUSTAINED) != 0)
    {
        text = text + ", held by the key";
    }
    return text;
}

java::String GusPatchPersistence::describeScaleKey(int key)
{
    return GeneralMidi::getNoteName(key);
}

java::String GusPatchPersistence::describeScale(int scale)
{
    return SampledRegionText::describeScale(scale / SCALE_OF_ONE);
}

java::String GusPatchPersistence::describeRate(int rate)
{
    return SampledRegionText::describeNumber(speedOf(rate), 1) + " dB in a second";
}

java::String GusPatchPersistence::describeOffset(int offset)
{
    return SampledRegionText::describeLoss(lossOf(offset));
}

java::String GusPatchPersistence::describeSweep(int sweep)
{
    return java::String("whole in ") + SampledRegionText::describeTime(sweep / OSCILLATION_UNITS);
}

java::String GusPatchPersistence::describeOscillationRate(int rate)
{
    return SampledRegionText::describeNumber(rate / OSCILLATION_UNITS, 1) + " Hz";
}

java::String GusPatchPersistence::describeDepth(int depth)
{
    return java::String::valueOf(java::Math::round(100.0 * depth / LAST_DEPTH)) + " % of the deepest one";
}

double GusPatchPersistence::balanceOf(int balance)
{
    return static_cast<double>(balance - CENTERED_BALANCE) /
           (balance < CENTERED_BALANCE ? CENTERED_BALANCE : LAST_BALANCE - CENTERED_BALANCE);
}

double GusPatchPersistence::speedOf(int rate)
{
    const double steps = (rate & SPEED_MASK) * CHIP_RATE / (1 << (BITS_OF_RANGE * (rate >> RANGE_SHIFT)));
    return steps / STEPS_OF_DOUBLE * DECIBELS_OF_DOUBLE;
}

double GusPatchPersistence::lossOf(int offset)
{
    return (LAST_OFFSET - offset) / OFFSETS_OF_DOUBLE * DECIBELS_OF_DOUBLE;
}

void GusPatchPersistence::setLoop(SampledRegion &region, unsigned int loopStart, unsigned int loopEnd, int fractions,
                                  int modes)
{
    if ((modes & LOOPED) == 0)
    {
        return;
    }
    const int frameSize = (modes & OF_16_BITS) != 0 ? 2 : 1;
    const double start = loopStart / frameSize + (fractions & FRACTION_MASK) / FRACTIONS;
    const double end = loopEnd / frameSize + ((fractions >> 4) & FRACTION_MASK) / FRACTIONS;
    const double frames = static_cast<double>(region.getSamples().size());
    const bool turned = (modes & IN_REVERSE) != 0;
    region.setLoop(turned ? frames - end : start, turned ? frames - start : end, (modes & LOOPED_BOTH_WAYS) != 0);
}

java::ArrayList<short> GusPatchPersistence::importSamples(PersistenceElement &in, int size, int modes)
{
    java::ArrayList<unsigned char> data;
    for (int i = 0; i < size; i++)
    {
        data.add(0);
    }
    PersistenceLabel *label = in.startLabel((modes & OF_16_BITS) != 0 ? "short[]" : "byte[]", "samples");
    if (size > 0)
    {
        check(in.readBytes(&data.get(0), 0, size));
    }
    in.endLabel(label);
    return samplesOf(data, modes);
}

java::ArrayList<short> GusPatchPersistence::samplesOf(const java::ArrayList<unsigned char> &data, int modes)
{
    const bool wide = (modes & OF_16_BITS) != 0;
    const int sign = (modes & UNSIGNED_SAMPLES) != 0 ? 0x8000 : 0;
    const int frames = static_cast<int>(data.size()) / (wide ? 2 : 1);
    java::ArrayList<short> samples;
    for (int i = 0; i < frames; i++)
    {
        const int frame = (modes & IN_REVERSE) != 0 ? frames - 1 - i : i;
        const int bits = wide ? data.get(2 * frame) | (data.get(2 * frame + 1) << 8) : data.get(frame) << 8;
        samples.add(static_cast<short>(bits ^ sign));
    }
    return samples;
}

SampledEnvelope GusPatchPersistence::importEnvelope(PersistenceElement &in)
{
    double levels[SampledEnvelope::LEVELS];
    double speeds[SampledEnvelope::LEVELS];
    PersistenceLabel *envelopeLabel = in.startLabel(ENVELOPE_TYPE, "envelope");
    PersistenceLabel *ratesLabel = in.startLabel(BYTES_TYPE, "rates");
    for (int i = 0; i < SampledEnvelope::LEVELS; i++)
    {
        speeds[i] = speedOf(importByte(in, "rate", describeRate));
    }
    in.endLabel(ratesLabel);

    PersistenceLabel *offsetsLabel = in.startLabel(BYTES_TYPE, "offsets");
    for (int i = 0; i < SampledEnvelope::LEVELS; i++)
    {
        levels[i] = lossOf(importByte(in, "offset", describeOffset));
    }
    in.endLabel(offsetsLabel);
    in.endLabel(envelopeLabel);
    return SampledEnvelope(levels, speeds, false);
}

SampledOscillation GusPatchPersistence::importOscillation(PersistenceElement &in, const char *name, double wholeDepth)
{
    PersistenceLabel *oscillationLabel = in.startLabel(OSCILLATION_TYPE, name);
    const int sweep = importByte(in, "sweep", describeSweep);
    const int rate = importByte(in, "rate", describeOscillationRate);
    const int depth = importByte(in, "depth", describeDepth);
    const SampledOscillation oscillation =
        depth == 0 ? SampledOscillation::still()
                   : SampledOscillation(rate / OSCILLATION_UNITS, depth / LAST_DEPTH * wholeDepth,
                                        sweep / OSCILLATION_UNITS);
    oscillationLabel->setText(
        SampledRegionText::describeOscillation(oscillation, java::String(name).equals("vibrato")));
    in.endLabel(oscillationLabel);
    return oscillation;
}

double GusPatchPersistence::pitchOf(unsigned int frequency)
{
    return frequency == 0 ? 0.0
                          : REFERENCE_PITCH + KEYS_OF_OCTAVE *
                                                  (java::Math::log10(frequency / REFERENCE_FREQUENCY) /
                                                   java::Math::log10(2.0));
}

void GusPatchPersistence::importFiles(const java::String &folder, const java::ArrayList<java::String> &files,
                                      SampledInstrumentBank &bank)
{
    for (long i = 0; i < files.size(); i++)
    {
        if (bank.hasFile(files.get(i)))
        {
            continue;
        }
        const java::String path = folder + "/" + files.get(i) + EXTENSION;
        FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
        if (in == nullptr)
        {
            throw java::IOException(java::String("GusPatchPersistence: can not open ") + path);
        }
        try
        {
            long length = 0;
            check(in->length(&length));
            bank.addInstrument(files.get(i), importPatch(*in, static_cast<int>(length)));
        }
        catch (const java::IOException &e)
        {
            delete in;
            throw java::IOException(e.getMessage() + ": " + path);
        }
        delete in;
    }
}
