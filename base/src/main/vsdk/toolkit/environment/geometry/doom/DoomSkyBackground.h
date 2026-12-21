#ifndef __DOOM_SKY_BACKGROUND__
#define __DOOM_SKY_BACKGROUND__

#include "java/lang/String.h"

/**
The sky of a map. Floors and ceilings whose flat is `flat` show the sky
instead of a flat, and the sky shows `texture`. The sky is not in the map
lumps: the rules of each game choose it (<game>/environment/geometry/doom).
*/
class DoomSkyBackground
{
  private:
    java::String flat;
    java::String texture;

  public:
    DoomSkyBackground();

    DoomSkyBackground(const java::String &inFlat, const java::String &inTexture);

    const java::String &getFlat() const;
    const java::String &getTexture() const;
};

inline DoomSkyBackground::DoomSkyBackground()
    : flat(), texture()
{
}

inline DoomSkyBackground::DoomSkyBackground(const java::String &inFlat, const java::String &inTexture)
    : flat(inFlat), texture(inTexture)
{
}

inline const java::String &DoomSkyBackground::getFlat() const
{
    return flat;
}

inline const java::String &DoomSkyBackground::getTexture() const
{
    return texture;
}

#endif
