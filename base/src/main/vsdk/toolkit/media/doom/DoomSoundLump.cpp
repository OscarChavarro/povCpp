#include "vsdk/toolkit/media/doom/DoomSoundLump.h"

DoomSoundLump::DoomSoundLump(const java::String &inName, const PcmSound &inSound, const java::String &inDescription)
    : name(inName), sound(inSound), description(inDescription)
{
}

java::String DoomSoundLump::describe() const
{
    return name + "  " + description;
}
