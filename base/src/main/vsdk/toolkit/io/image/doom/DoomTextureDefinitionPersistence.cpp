#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"

#include "java/io/IOException.h"
#include "vsdk/toolkit/io/PersistenceElement.h"

constexpr int DoomTextureDefinitionPersistence::DOOM_TEXTURE_SIZE;
constexpr int DoomTextureDefinitionPersistence::DOOM_PATCH_SIZE;
constexpr int DoomTextureDefinitionPersistence::STRIFE_TEXTURE_SIZE;
constexpr int DoomTextureDefinitionPersistence::STRIFE_PATCH_SIZE;
constexpr int DoomTextureDefinitionPersistence::COUNT_SIZE;
constexpr int DoomTextureDefinitionPersistence::OFFSET_SIZE;
constexpr int DoomTextureDefinitionPersistence::TEXTURE_NAME_SIZE;
constexpr const char *DoomTextureDefinitionPersistence::PATCH_NAMES_TYPE;
constexpr const char *DoomTextureDefinitionPersistence::NAMES_TYPE;
constexpr const char *DoomTextureDefinitionPersistence::TEXTURES_TYPE;
constexpr const char *DoomTextureDefinitionPersistence::TEXTURE_TYPE;
constexpr const char *DoomTextureDefinitionPersistence::OFFSETS_TYPE;
constexpr const char *DoomTextureDefinitionPersistence::PLACEMENTS_TYPE;
constexpr const char *DoomTextureDefinitionPersistence::PLACEMENT_TYPE;
constexpr const char *DoomTextureDefinitionPersistence::PATCH_INDEX_TYPE;

bool DoomTextureDefinitionPersistence::hasSizes(const java::ArrayList<int> &ends, int firstOffset, int textureSize,
                                                int patchSize)
{
    int offset = firstOffset;
    for (int i = 0; i < ends.size(); i++)
    {
        // In more bits, since the offsets of a wrong lump may be any number
        const long long patchesSize = static_cast<long long>(ends.get(i)) - offset - textureSize;
        if (patchesSize < 0 || patchesSize % patchSize != 0)
        {
            return false;
        }
        offset = ends.get(i);
    }
    return true;
}

bool DoomTextureDefinitionPersistence::isStrife(const java::ArrayList<int> &offsets, int length)
{
    if (offsets.isEmpty())
    {
        return false;
    }
    java::ArrayList<int> ends;
    for (int i = 1; i < offsets.size(); i++)
    {
        ends.add(offsets.get(i));
    }
    const int first = offsets.get(0);
    if (!hasSizes(ends, first, STRIFE_TEXTURE_SIZE, STRIFE_PATCH_SIZE))
    {
        return false;
    }
    if (!hasSizes(ends, first, DOOM_TEXTURE_SIZE, DOOM_PATCH_SIZE))
    {
        return true;
    }
    // Both ones fit between the offsets: the end of the last texture, when nothing follows it, tells them apart
    ends.add(length);
    return hasSizes(ends, first, STRIFE_TEXTURE_SIZE, STRIFE_PATCH_SIZE) &&
           !hasSizes(ends, first, DOOM_TEXTURE_SIZE, DOOM_PATCH_SIZE);
}

void DoomTextureDefinitionPersistence::fail(const char *message)
{
    throw java::IOException(java::String("DoomTextureDefinitionPersistence: ") + message);
}

void DoomTextureDefinitionPersistence::check(int status)
{
    if (status != PERSISTENCE_OK)
    {
        fail("can not read the lump");
    }
}

int DoomTextureDefinitionPersistence::readInt16LE(PersistenceElement &in)
{
    int value = 0;
    check(in.readInt16LE(&value));
    return value;
}

int DoomTextureDefinitionPersistence::readInt32LE(PersistenceElement &in)
{
    int value = 0;
    check(in.readInt32LE(&value));
    return value;
}

DoomPatchNames DoomTextureDefinitionPersistence::importPatchNames(PersistenceElement &in, int length)
{
    if (length < COUNT_SIZE)
    {
        fail("the lump has no count of patch names");
    }
    DoomPatchNames patchNames;
    PersistenceLabel *label = in.startLabel(PATCH_NAMES_TYPE, "patchNames");
    try
    {
        unsigned int patchCount = 0;
        check(in.readUInt32LE(&patchCount));
        if (patchCount > static_cast<unsigned int>((length - COUNT_SIZE) / DoomPatchNames::NAME_SIZE))
        {
            fail("the count of patch names is not valid");
        }
        PersistenceLabel *namesLabel = in.startLabel(NAMES_TYPE, "names");
        for (unsigned int i = 0; i < patchCount; i++)
        {
            java::String patchName;
            check(in.readFixedSizeAsciiString(DoomPatchNames::NAME_SIZE, &patchName));
            patchNames.add(patchName);
        }
        in.endLabel(namesLabel);
    }
    catch (...)
    {
        in.endLabel(label);
        throw;
    }
    in.endLabel(label);
    return patchNames;
}

java::ArrayList<DoomTextureDefinition> DoomTextureDefinitionPersistence::importTextureDefinitions(
    PersistenceElement &in, int length, const DoomPatchNames &patchNames)
{
    if (length < COUNT_SIZE)
    {
        fail("the lump has no count of textures");
    }
    long start = 0;
    check(in.position(&start));
    PersistenceLabel *label = in.startLabel(TEXTURES_TYPE, "textureDefinitions");
    try
    {
        const int textureCount = readInt32LE(in);
        if (textureCount < 0 || textureCount > (length - COUNT_SIZE) / OFFSET_SIZE)
        {
            fail("the count of textures is not valid");
        }
        java::ArrayList<int> offsets;
        PersistenceLabel *offsetsLabel = in.startLabel(OFFSETS_TYPE, "offsets");
        for (int i = 0; i < textureCount; i++)
        {
            const int offset = readInt32LE(in);
            offsets.add(offset);
        }
        in.endLabel(offsetsLabel);
        const java::ArrayList<DoomTextureDefinition> textures =
            importTextures(in, start, length, offsets, patchNames);
        in.endLabel(label);
        label = nullptr;
        return textures;
    }
    catch (...)
    {
        // It also ends the labels started inside it
        if (label != nullptr)
        {
            in.endLabel(label);
        }
        throw;
    }
}

java::ArrayList<DoomTextureDefinition> DoomTextureDefinitionPersistence::importTextures(
    PersistenceElement &in, long start, int length, const java::ArrayList<int> &offsets,
    const DoomPatchNames &patchNames)
{
    const bool strife = isStrife(offsets, length);
    const int textureSize = strife ? STRIFE_TEXTURE_SIZE : DOOM_TEXTURE_SIZE;
    java::ArrayList<DoomTextureDefinition> textures;
    PersistenceLabel *texturesLabel = in.startLabel(TEXTURES_TYPE, "textures");
    for (int i = 0; i < offsets.size(); i++)
    {
        const int offset = offsets.get(i);
        if (offset < 0 || offset > length - textureSize)
        {
            fail("a texture is out of the lump");
        }
        long position = 0;
        check(in.position(&position));
        if (position != start + offset)
        {
            check(in.seek(start + offset));
        }
        PersistenceLabel *textureLabel = in.startLabel(TEXTURE_TYPE, "texture");
        textures.add(importTexture(in, length - offset - textureSize, strife, patchNames));
        in.endLabel(textureLabel);
    }
    in.endLabel(texturesLabel);
    return textures;
}

DoomTextureDefinition DoomTextureDefinitionPersistence::importTexture(PersistenceElement &in, int room, bool strife,
                                                                      const DoomPatchNames &patchNames)
{
    java::String name;
    check(in.readFixedSizeAsciiString(TEXTURE_NAME_SIZE, &name));
    // masked, which nothing uses
    readInt32LE(in);
    const int width = readInt16LE(in);
    const int height = readInt16LE(in);
    if (!strife)
    {
        // columnDirectory, which nothing uses
        readInt32LE(in);
    }
    const int patchCount = readInt16LE(in);
    if (patchCount > room / (strife ? STRIFE_PATCH_SIZE : DOOM_PATCH_SIZE))
    {
        fail("a texture has patches out of the lump");
    }
    return DoomTextureDefinition(name, width, height, importPlacements(in, patchCount, strife, patchNames));
}

java::ArrayList<DoomPatchPlacement> DoomTextureDefinitionPersistence::importPlacements(
    PersistenceElement &in, int patchCount, bool strife, const DoomPatchNames &patchNames)
{
    java::ArrayList<DoomPatchPlacement> patches;
    PersistenceLabel *patchesLabel = in.startLabel(PLACEMENTS_TYPE, "patches");
    for (int i = 0; i < patchCount; i++)
    {
        PersistenceLabel *patchLabel = in.startLabel(PLACEMENT_TYPE, "patch");
        const int originX = readInt16LE(in);
        const int originY = readInt16LE(in);
        PersistenceLabel *indexLabel = in.startLabel(PATCH_INDEX_TYPE, "patchIndex");
        const int patchIndex = readInt16LE(in);
        if (patchIndex < 0 || patchIndex >= patchNames.getCount())
        {
            fail("a texture refers to a patch that PNAMES has not");
        }
        const java::String &name = patchNames.getName(patchIndex);
        indexLabel->setText(java::String::valueOf(patchIndex) + ": " + name);
        in.endLabel(indexLabel);
        if (!strife)
        {
            // stepDirection and colorMap, which nothing uses
            readInt16LE(in);
            readInt16LE(in);
        }
        patchLabel->setText(name + " at (" + java::String::valueOf(originX) + ", " +
                            java::String::valueOf(originY) + ")");
        patches.add(DoomPatchPlacement(name, originX, originY, patchIndex));
        in.endLabel(patchLabel);
    }
    in.endLabel(patchesLabel);
    return patches;
}
