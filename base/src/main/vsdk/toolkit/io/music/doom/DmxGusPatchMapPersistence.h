#ifndef __VSDK_DMX_GUS_PATCH_MAP_PERSISTENCE__
#define __VSDK_DMX_GUS_PATCH_MAP_PERSISTENCE__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

class PersistenceElement;
class SampledInstrumentMap;

/**
Reads which patch of the Gravis UltraSound plays each instrument in the Doom engine (the DMXGUS lump, DMXGUSC in some
IWADs) as a `SampledInstrumentMap`. The lump is a text with a line for each instrument and its fields separated by
commas (the instrument, its patch with 256, 512, 768 and 1024 KB in the card, and the name of the patch), up to the end
of the lump or its first null character. A # starts a comment that goes to the end of the line; the lines with fewer
fields, as the empty ones and the comments, are not patches.

What is of DMX stays here: its instruments are the programs of General MIDI and then 128 plus each key of the
percussion, the patch depends on the memory of the card, and its file is the one named in the first line that has that
patch, which is not always the line of the patch itself.

C++ port of Java's `vsdk.toolkit.io.music.doom.DmxGusPatchMapPersistence`.
*/
class DmxGusPatchMapPersistence
{
  public:
    /// The fields of a line of a patch
    static constexpr int FIELDS = 6;
    /// The memory of the cards with all the patches, in kilobytes
    static constexpr int WHOLE_MEMORY = 1024;
    /// The memory of a synthesizer that is not a card: each instrument has its own patch
    static constexpr int UNLIMITED_MEMORY = 0;

  private:
    static constexpr int MEMORY_STEP = 256;
    static constexpr int MEMORY_SIZES = 4;
    static constexpr int FIRST_PERCUSSION = 128;
    /// The percussion of the driver of the card, which has more keys than the one of General MIDI
    static constexpr int FIRST_PATCHED_KEY = 27;
    static constexpr int LAST_PATCHED_KEY = 87;
    static constexpr int INSTRUMENTS = FIRST_PERCUSSION + GeneralMidi::KEYS;

    DmxGusPatchMapPersistence();

    /**
    The fields of a line without its comment, separated by commas and without the spaces at their ends
    */
    static java::ArrayList<java::String> splitLine(const java::String &line);

    /**
    @param fileOfPatch the name of each patch of INSTRUMENTS
    */
    static void addPatch(SampledInstrumentMap &map, java::String *fileOfPatch,
                         const java::ArrayList<java::String> &fields, int memory);

    static bool isInstrument(int instrument);

  public:
    /**
    The map of the lump, owned by the caller. Throws java::IOException when the lump can not be read or a number of a
    patch is not a number.
    @param memory the memory of the card, in kilobytes, or UNLIMITED_MEMORY
    */
    static SampledInstrumentMap *importPatchMap(PersistenceElement &in, int length, int memory);
};

#endif
