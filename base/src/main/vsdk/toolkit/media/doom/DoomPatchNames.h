#ifndef __VSDK_DOOM_PATCH_NAMES__
#define __VSDK_DOOM_PATCH_NAMES__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

/**
The names of the patches of the walls (the PNAMES lump of the Doom engine): the number of patches, an unsigned
integer of 32 bits, and that many names of NAME_SIZE characters, a shorter one ended by null characters. Each name is
the one of a lump, in capitals or not, and the patches of the textures of TEXTURE1 and TEXTURE2 say it by its place
here (DoomPatchPlacement).

C++ port of Java's `vsdk.toolkit.media.doom.DoomPatchNames`.
*/
class DoomPatchNames
{
  private:
    java::ArrayList<java::String> names;

  public:
    /// The characters of each name
    static constexpr int NAME_SIZE = 8;

    /**
    No names: they are given with add
    */
    DoomPatchNames();

    /**
    Adds the name of a patch after the others
    */
    void add(const java::String &name);

    /**
    Adds the names of another table after the others
    */
    void addAll(const DoomPatchNames &other);

    /**
    The number of patches
    */
    int getCount() const;

    /**
    The name of a patch, from its place in the table (0 to getCount() - 1)
    */
    const java::String &getName(int patch) const;
};

inline DoomPatchNames::DoomPatchNames()
    : names()
{
}

inline void DoomPatchNames::add(const java::String &name)
{
    names.add(name);
}

inline void DoomPatchNames::addAll(const DoomPatchNames &other)
{
    names.addAll(other.names);
}

inline int DoomPatchNames::getCount() const
{
    return static_cast<int>(names.size());
}

inline const java::String &DoomPatchNames::getName(int patch) const
{
    return names.get(patch);
}

#endif
