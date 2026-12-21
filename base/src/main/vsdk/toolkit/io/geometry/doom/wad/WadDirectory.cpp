#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"

int WadDirectory::findLump(const java::String &name) const
{
    for (int i = getLumpCount() - 1; i >= 0; i--)
    {
        if (lumps.get(i).getName().equalsIgnoreCase(name))
        {
            return i;
        }
    }
    return -1;
}
