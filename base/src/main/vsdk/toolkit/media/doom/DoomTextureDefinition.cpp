#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"

DoomTextureDefinition::DoomTextureDefinition()
    : name(), width(0), height(0), patches()
{
}

DoomTextureDefinition::DoomTextureDefinition(const java::String &inName, int inWidth, int inHeight,
                                             const java::ArrayList<DoomPatchPlacement> &inPatches)
    : name(inName), width(inWidth), height(inHeight), patches(inPatches)
{
}

DoomPicture DoomTextureDefinition::compose(const java::ArrayList<DoomPicture> &pictures) const
{
    java::ArrayList<unsigned char> indexes;
    java::ArrayList<unsigned char> opaque;
    for (int i = 0; i < width * height; i++)
    {
        indexes.add(0);
        opaque.add(0);
    }
    for (int p = 0; p < patches.size() && p < pictures.size(); p++)
    {
        const DoomPicture &picture = pictures.get(p);
        const DoomPatchPlacement &placement = patches.get(p);
        for (int y = 0; y < picture.getHeight(); y++)
        {
            const int ty = placement.getOriginY() + y;
            for (int x = 0; x < picture.getWidth(); x++)
            {
                const int tx = placement.getOriginX() + x;
                if (tx < 0 || tx >= width || ty < 0 || ty >= height || !picture.isOpaque(x, y))
                {
                    continue;
                }
                indexes.set(ty * width + tx, static_cast<unsigned char>(picture.getIndex(x, y)));
                opaque.set(ty * width + tx, 1);
            }
        }
    }
    return DoomPicture(width, height, 0, 0, indexes, opaque);
}
