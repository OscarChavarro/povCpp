#ifndef __VSDK_GUS_PATCH_PERSISTENCE__
#define __VSDK_GUS_PATCH_PERSISTENCE__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/SampledOscillation.h"

class PersistenceElement;
class SampledInstrument;
class SampledInstrumentBank;
class SampledRegion;

/**
Reads the patches of the Gravis UltraSound (PAT files of the versions 1.00 and 1.10), which Timidity and the freepats
use too, as `SampledInstrument`s: a header, an instrument, its layers, and the recorded sounds of each one with their
pitches, their loops, their envelopes and their samples, of 8 or 16 bits. Every number is little endian.

What is of the card stays here: the six points of an envelope are volumes of its chip (GF1), where 16 steps are the
double of loudness, with a speed for each one of a mantissa of 6 bits and one of four ranges; the loops count bytes,
with sixteenths of a frame; the frequencies are in thousandths of a hertz; and the sweeps, the rates and the depths of
the tremolo and the vibrato are the ones that Timidity takes. A sound of samples in reverse is turned around.

Each field is read on its own, inside the labels of its layer, its region and its envelope, whose texts tell what the
numbers of the card are.

C++ port of Java's `vsdk.toolkit.io.music.GusPatchPersistence`.
*/
class GusPatchPersistence
{
  public:
    static const char *const EXTENSION;

  private:
    GusPatchPersistence();

    /**
    Throws java::IOException when the status of an operation is not
    PERSISTENCE_OK
    */
    static void check(int status);

    /**
    What the label of the patch has
    @param text what the label says
    */
    static SampledInstrument *importFields(PersistenceElement &in, int length, java::String &text);

    static void importHeader(PersistenceElement &in);

    /**
    The count of the regions of the layer, which are added to the ones of the layers before it
    @param room the bytes up to the end of the file
    */
    static int importLayer(PersistenceElement &in, int room, java::ArrayList<SampledRegion> &regions);

    static SampledRegion importRegion(PersistenceElement &in, int room);

    static int importByte(PersistenceElement &in, const char *name, java::String (*describe)(int));

    static int importShort(PersistenceElement &in, const char *name, java::String (*describe)(int));

    static unsigned int importFrequency(PersistenceElement &in, const char *name);

    static java::String describeRegion(const SampledRegion &region);

    static java::String describeSounds(int count);

    static java::String describeFractions(int fractions);

    static java::String describeFrequency(unsigned int frequency);

    static java::String describeBalance(int balance);

    static java::String describeModes(int modes);

    static java::String describeScaleKey(int key);

    static java::String describeScale(int scale);

    static java::String describeRate(int rate);

    static java::String describeOffset(int offset);

    static java::String describeSweep(int sweep);

    static java::String describeOscillationRate(int rate);

    static java::String describeDepth(int depth);

    static double balanceOf(int balance);

    /**
    The decibels of a second of a rate of an envelope
    */
    static double speedOf(int rate);

    /**
    The decibels that an offset of an envelope takes
    */
    static double lossOf(int offset);

    static void setLoop(SampledRegion &region, unsigned int loopStart, unsigned int loopEnd, int fractions, int modes);

    /**
    The samples of a region, read at once, as the ones of 16 bits with a sign
    */
    static java::ArrayList<short> importSamples(PersistenceElement &in, int size, int modes);

    static java::ArrayList<short> samplesOf(const java::ArrayList<unsigned char> &data, int modes);

    /**
    The six points of an envelope: the speeds of the ways to them, and then their volumes. Whether the key holds it is
    in the modes, which come later.
    */
    static SampledEnvelope importEnvelope(PersistenceElement &in);

    /**
    @param wholeDepth the depth of its maximum
    */
    static SampledOscillation importOscillation(PersistenceElement &in, const char *name, double wholeDepth);

    static double pitchOf(unsigned int frequency);

  public:
    /**
    The instrument of a patch, owned by the caller. Throws java::IOException when it can not be read or it is not a
    patch.
    */
    static SampledInstrument *importPatch(PersistenceElement &in, int length);

    /**
    Adds to a bank the instruments of some files of its map, without their extension, from a folder; the ones that it
    has are left alone. Throws java::IOException when one can not be read.
    */
    static void importFiles(const java::String &folder, const java::ArrayList<java::String> &files,
                            SampledInstrumentBank &bank);
};

#endif
