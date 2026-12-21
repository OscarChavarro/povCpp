#include <cstring>

#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"

constexpr const char *WadArchivePersistence::DIRECTORY_TYPE;
constexpr const char *WadArchivePersistence::LUMP_TYPE;

constexpr int WadArchivePersistence::HEADER_SIZE;
constexpr int WadArchivePersistence::ENTRY_SIZE;
constexpr int WadArchivePersistence::NAME_SIZE;
constexpr int WadArchivePersistence::IDENTIFICATION_SIZE;

void WadArchivePersistence::check(int status, const char *what)
{
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException(java::String("WadArchivePersistence: can not ") + what + " (status " +
                                java::String::valueOf(static_cast<long>(status)) + ")");
    }
}

int WadArchivePersistence::readInt(PersistenceElement &in)
{
    int value = 0;
    check(in.readInt32LE(&value), "read the directory");
    return value;
}

void WadArchivePersistence::writeText(PersistenceElement &out, const java::String &text, int size)
{
    unsigned char bytes[WadArchivePersistence::NAME_SIZE] = {};
    const int length = text.length() < size ? text.length() : size;
    memcpy(bytes, text.c_str(), length);
    check(out.writeBytes(bytes, 0, size), "write the directory");
}

WadDirectory WadArchivePersistence::importDirectory(PersistenceElement &in)
{
    const WadHeader header = importHeader(in);
    check(in.seek(header.getDirectoryPosition()), "seek the directory");
    return importEntries(in, header);
}

WadHeader WadArchivePersistence::importHeader(PersistenceElement &in)
{
    check(in.seek(0), "seek the header");
    PersistenceLabel *directoryLabel = in.startLabel(DIRECTORY_TYPE, "header");
    java::String identification;
    check(in.readFixedSizeAsciiString(IDENTIFICATION_SIZE, &identification), "read the header");
    const int count = readInt(in);
    const int directoryPosition = readInt(in);
    in.endLabel(directoryLabel);
    if (count < 0 || directoryPosition < 0)
    {
        throw java::IOException("WadArchivePersistence: not a WAD file");
    }
    return WadHeader(identification, count, directoryPosition);
}

WadDirectory WadArchivePersistence::importEntries(PersistenceElement &in, const WadHeader &header)
{
    const int count = header.getLumpCount();
    const java::String &identification = header.getIdentification();
    java::ArrayList<WadLump> lumps(count);
    PersistenceLabel *lumpsLabel = in.startLabel(DIRECTORY_TYPE, "lumps");
    for (int i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(LUMP_TYPE, "lump");
        const int position = readInt(in);
        const int size = readInt(in);
        java::String name;
        check(in.readFixedSizeAsciiString(NAME_SIZE, &name), "read the directory");
        lumps.add(WadLump(name, position, size));
        in.endLabel(label);
    }
    in.endLabel(lumpsLabel);
    return WadDirectory(identification, lumps);
}

java::ArrayList<unsigned char> WadArchivePersistence::importLump(PersistenceElement &in, const WadLump &lump)
{
    java::ArrayList<unsigned char> bytes(lump.getSize());
    if (lump.getSize() <= 0)
    {
        return bytes;
    }
    unsigned char *data = new unsigned char[lump.getSize()];
    const int seek = in.seek(lump.getPosition());
    const int read = seek == PERSISTENCE_OK ? in.readBytes(data, 0, lump.getSize()) : seek;
    if (read == PERSISTENCE_OK)
    {
        for (int i = 0; i < lump.getSize(); i++)
        {
            bytes.add(data[i]);
        }
    }
    delete[] data;
    check(read, "read a lump");
    return bytes;
}

void WadArchivePersistence::exportHeader(PersistenceElement &out, const WadDirectory &directory,
                                         int directoryPosition)
{
    writeText(out, directory.getIdentification(), IDENTIFICATION_SIZE);
    check(out.writeInt32LE(directory.getLumpCount()), "write the header");
    check(out.writeInt32LE(directoryPosition), "write the header");
}

void WadArchivePersistence::exportDirectory(PersistenceElement &out, const WadDirectory &directory)
{
    for (int i = 0; i < directory.getLumpCount(); i++)
    {
        const WadLump &lump = directory.getLump(i);
        check(out.writeInt32LE(lump.getPosition()), "write the directory");
        check(out.writeInt32LE(lump.getSize()), "write the directory");
        writeText(out, lump.getName(), NAME_SIZE);
    }
}
