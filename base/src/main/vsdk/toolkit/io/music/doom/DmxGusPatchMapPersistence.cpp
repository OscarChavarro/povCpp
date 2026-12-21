#include "java/io/IOException.h"
#include "java/lang/Integer.h"
#include "java/lang/Math.h"
#include "java/lang/NumberFormatException.h"

#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/music/doom/DmxGusPatchMapPersistence.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"

constexpr int DmxGusPatchMapPersistence::FIELDS;
constexpr int DmxGusPatchMapPersistence::WHOLE_MEMORY;
constexpr int DmxGusPatchMapPersistence::UNLIMITED_MEMORY;
constexpr int DmxGusPatchMapPersistence::MEMORY_STEP;
constexpr int DmxGusPatchMapPersistence::MEMORY_SIZES;
constexpr int DmxGusPatchMapPersistence::FIRST_PERCUSSION;
constexpr int DmxGusPatchMapPersistence::FIRST_PATCHED_KEY;
constexpr int DmxGusPatchMapPersistence::LAST_PATCHED_KEY;
constexpr int DmxGusPatchMapPersistence::INSTRUMENTS;

java::ArrayList<java::String> DmxGusPatchMapPersistence::splitLine(const java::String &line)
{
    java::ArrayList<java::String> fields;
    const int comment = line.indexOf('#');
    const java::String text = comment < 0 ? line : line.substring(0, comment);
    int start = 0;

    for (int comma = text.indexOf(','); comma >= 0; comma = text.indexOf(',', start))
    {
        fields.add(text.substring(start, comma).trim());
        start = comma + 1;
    }
    fields.add(text.substring(start).trim());
    return fields;
}

SampledInstrumentMap *DmxGusPatchMapPersistence::importPatchMap(PersistenceElement &in, int length, int memory)
{
    const DoomLumpBytes lump(in, length, "DmxGusPatchMapPersistence",
                             "vsdk.toolkit.media.music.synthesis.SampledInstrumentMap", "patches");
    SampledInstrumentMap map;
    java::String fileOfPatch[INSTRUMENTS];
    java::String line;

    bool ended = false;
    for (int i = 0; i <= lump.size() && !ended; i++)
    {
        const char c = i < lump.size() ? static_cast<char>(lump.readUnsignedByte(i)) : 0;
        ended = c == 0;
        if (!ended && c != '\n')
        {
            line += c;
            continue;
        }
        const java::ArrayList<java::String> fields = splitLine(line);
        line = java::String();
        if (static_cast<int>(fields.size()) < FIELDS)
        {
            continue;
        }
        try
        {
            addPatch(map, fileOfPatch, fields, memory);
        }
        catch (const java::NumberFormatException &)
        {
            lump.fail("a number of a patch is not a number");
        }
    }
    return new SampledInstrumentMap(map);
}

void DmxGusPatchMapPersistence::addPatch(SampledInstrumentMap &map, java::String *fileOfPatch,
                                         const java::ArrayList<java::String> &fields, int memory)
{
    int numbers[1 + MEMORY_SIZES];
    for (int i = 0; i < 1 + MEMORY_SIZES; i++)
    {
        numbers[i] = java::Integer::parseInt(fields.get(i));
    }
    const int instrument = numbers[0];
    const int patch = numbers[java::Math::max(1, java::Math::min(MEMORY_SIZES, memory / MEMORY_STEP))];
    if (!isInstrument(instrument) || patch < 0 || patch >= INSTRUMENTS)
    {
        return;
    }
    if (fileOfPatch[patch].length() == 0)
    {
        fileOfPatch[patch] = fields.get(FIELDS - 1);
    }
    const java::String &file = memory == UNLIMITED_MEMORY ? fields.get(FIELDS - 1) : fileOfPatch[patch];
    if (instrument < FIRST_PERCUSSION)
    {
        map.setProgramFile(instrument, file);
    }
    else
    {
        map.setPercussionFile(instrument - FIRST_PERCUSSION, file);
    }
}

bool DmxGusPatchMapPersistence::isInstrument(int instrument)
{
    const int key = instrument - FIRST_PERCUSSION;
    return (instrument >= 0 && instrument < FIRST_PERCUSSION) ||
           (key >= FIRST_PATCHED_KEY && key <= LAST_PATCHED_KEY);
}
