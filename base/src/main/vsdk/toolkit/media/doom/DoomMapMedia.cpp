#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"

DoomMapMedia::DoomMapMedia(RGBColorPalette *inPalette, const java::ArrayList<java::String> &inTextureNames,
                           const java::ArrayList<DoomPicture> &inTextures,
                           const java::ArrayList<java::String> &inFlatNames,
                           const java::ArrayList<DoomPicture> &inFlats,
                           const DoomPicture &inSky)
    : palette(inPalette), textureNames(inTextureNames), textures(inTextures), flatNames(inFlatNames), flats(inFlats),
      sky(inSky), none(), animations()
{
}

DoomMapMedia::DoomMapMedia(RGBColorPalette *inPalette, const java::ArrayList<java::String> &inTextureNames,
                           const java::ArrayList<DoomPicture> &inTextures,
                           const java::ArrayList<java::String> &inFlatNames,
                           const java::ArrayList<DoomPicture> &inFlats,
                           const DoomPicture &inSky, const java::ArrayList<DoomPictureAnimation> &inAnimations)
    : palette(inPalette), textureNames(inTextureNames), textures(inTextures), flatNames(inFlatNames), flats(inFlats),
      sky(inSky), none(), animations(inAnimations)
{
}

DoomMapMedia::~DoomMapMedia()
{
    delete palette;
}

int DoomMapMedia::find(const java::ArrayList<java::String> &names, const java::String &name)
{
    for (int i = 0; i < names.size(); i++)
    {
        if (names.get(i).equalsIgnoreCase(name))
        {
            return i;
        }
    }
    return -1;
}

const DoomPicture &DoomMapMedia::getTexture(const java::String &name) const
{
    const int i = find(textureNames, name);
    return i < 0 ? none : textures.get(i);
}

const DoomPicture &DoomMapMedia::getFlat(const java::String &name) const
{
    const int i = find(flatNames, name);
    return i < 0 ? none : flats.get(i);
}

const DoomPictureAnimation *DoomMapMedia::findAnimation(const java::String &name, bool flat) const
{
    for (int i = 0; i < animations.size(); i++)
    {
        if (animations.get(i).isFlat() == flat && animations.get(i).indexOf(name) >= 0)
        {
            return &animations.get(i);
        }
    }
    return nullptr;
}
