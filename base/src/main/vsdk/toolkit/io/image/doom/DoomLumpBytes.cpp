#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"

DoomLumpBytes::DoomLumpBytes(PersistenceElement &in, int length, const char *inReader, const char *type,
                             const char *name)
    : reader(inReader), bytes()
{
    if (length < 0)
    {
        fail("negative length");
    }
    for (int i = 0; i < length; i++)
    {
        bytes.add(0);
    }
    PersistenceLabel *label = in.startLabel(type, name);
    const int status = length == 0 ? PERSISTENCE_OK : in.readBytes(&bytes.get(0), 0, length);
    in.endLabel(label);
    if (status != PERSISTENCE_OK)
    {
        fail("can not read the lump");
    }
}

int DoomLumpBytes::readUnsignedByte(int position) const
{
    if (position < 0 || position >= size())
    {
        fail("read past the end of the lump");
    }
    return bytes.get(position);
}

int DoomLumpBytes::readShort(int position) const
{
    const int value = readUnsignedByte(position) | (readUnsignedByte(position + 1) << 8);
    return value >= 0x8000 ? value - 0x10000 : value;
}

int DoomLumpBytes::readInt(int position) const
{
    const unsigned int value = static_cast<unsigned int>(readUnsignedByte(position)) |
                               (static_cast<unsigned int>(readUnsignedByte(position + 1)) << 8) |
                               (static_cast<unsigned int>(readUnsignedByte(position + 2)) << 16) |
                               (static_cast<unsigned int>(readUnsignedByte(position + 3)) << 24);
    return static_cast<int>(value);
}

java::String DoomLumpBytes::readName(int position) const
{
    return readText(position, 8);
}

java::String DoomLumpBytes::readText(int position, int length) const
{
    java::String text;
    for (int i = 0; i < length; i++)
    {
        const char c = static_cast<char>(readUnsignedByte(position + i));
        if (c == 0)
        {
            break;
        }
        text += c;
    }
    return text;
}

void DoomLumpBytes::fail(const char *message) const
{
    throw java::IOException(java::String(reader) + ": " + message);
}
