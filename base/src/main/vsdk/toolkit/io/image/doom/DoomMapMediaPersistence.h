#ifndef __VSDK_DOOM_MAP_MEDIA_PERSISTENCE__
#define __VSDK_DOOM_MAP_MEDIA_PERSISTENCE__

#include "java/util/HashMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"

class PersistenceElement;

/**
Reads, from the element that holds a whole WAD file, the images that a map
shows (DoomMapMedia): the palette (PLAYPAL), the wall textures its sides
name, composed from their patches (PNAMES, TEXTURE1, TEXTURE2), the flats
its sectors name (lumps between F_START and F_END, or FF_START and FF_END),
but the flat of the sky, that is not drawn, and the sky texture of the map.
The textures that the map may show later (the other texture of each of its
switches) are given apart.
When the map shows a frame of an animation of the engine
(DoomPictureAnimationRange), all the frames of the animation are read.
As in the engine, the first definition of a texture counts, and a patch is
the last lump of its name. A lump that can not be read throws
java::IOException.
*/
class DoomMapMediaPersistence
{
  private:
    static void seekLump(PersistenceElement &wad, const WadLump &lump);

    /**
    Adds the name, once, when it names something
    */
    static void addName(java::ArrayList<java::String> &names, const java::String &name);

    /**
    The texture of the name, composed from its patches; empty when it is not defined
    */
    static DoomPicture importTexture(PersistenceElement &wad, const WadDirectory &directory,
                                     const java::ArrayList<DoomTextureDefinition> &definitions,
                                     const java::String &name);

    /**
    The animation that takes the pictures from the first to the last in a list of names, with its names added to those
    of the map, when the map has one of them; a range that the WAD has not, or with a single picture, gives none
    @param first the place of the first picture in the names of the WAD, or -1
    @param last the place of the last picture in the names of the WAD, or -1
    */
    static void addAnimation(java::ArrayList<DoomPictureAnimation> &animations, bool flat,
                             const java::ArrayList<java::String> &namesOfTheWad, int first, int last,
                             java::ArrayList<java::String> &namesOfTheMap);

    /**
    Adds the animations of the wall textures of the map, in the order of their definitions
    */
    static void addTextureAnimations(java::ArrayList<DoomPictureAnimation> &animations,
                                     const java::ArrayList<DoomTextureDefinition> &definitions,
                                     java::ArrayList<java::String> &textureNames);

    /**
    Adds the animations of the flats of the map, in the order of the directory
    */
    static void addFlatAnimations(java::ArrayList<DoomPictureAnimation> &animations, const WadDirectory &directory,
                                  const java::HashMap<java::String, int> &flatIndex,
                                  java::ArrayList<java::String> &flatNames);

  public:
    /**
    The definitions of TEXTURE1 and then of TEXTURE2, when the WAD has them
    */
    static java::ArrayList<DoomTextureDefinition> importDefinitions(PersistenceElement &wad,
                                                                    const WadDirectory &directory);

    /**
    The index of the last lump of each name, in upper case, between the markers of the flats: the flats of the
    directory, found in one pass
    */
    static java::HashMap<java::String, int> indexFlats(const WadDirectory &directory);

    /**
    The media of the map, owned by the caller
    */
    static DoomMapMedia *importMedia(PersistenceElement &wad, const WadDirectory &directory, const DoomMap &map);
    /**
    The same, with the textures of the sides and the other textures given
    */
    static DoomMapMedia *importMedia(PersistenceElement &wad, const WadDirectory &directory, const DoomMap &map,
                                     const java::ArrayList<java::String> &otherTextureNames);
};

#endif
