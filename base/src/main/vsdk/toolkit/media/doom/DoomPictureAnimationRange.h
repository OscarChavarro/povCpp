#ifndef __DOOM_PICTURE_ANIMATION_RANGE__
#define __DOOM_PICTURE_ANIMATION_RANGE__

/**
The animations of the pictures of the Doom engine (the table animdefs of P_InitPicAnims): the flats (the liquids) and
the wall textures that change while the game is played. Each one is given by the names of its first and its last
picture; its frames are all the pictures between them in the order of the WAD, so the names between them are not here.
A WAD has only the ones of its episodes.

C++ port of Java's `vsdk.toolkit.media.doom.DoomPictureAnimationRange`.
C++ port note: the Java enum fields, `TICS_PER_FRAME`, the array `values()` and `name()` are the members of
`DoomPictureAnimationRangeUtil` (the convention of the C++ port for Java enums, see `DoomMapThingTypeUtil`).
*/
enum class DoomPictureAnimationRange {
    NUKAGE,
    FWATER,
    SWATER,
    LAVA,
    BLOOD,
    RROCK,
    SLIME_WATER,
    SLIME_BROWN,
    SLIME_ROCK,
    BLODGR,
    SLADRIP,
    BLODRIP,
    FIREWALL,
    GSTFONT,
    FIRELAVA,
    FIREMAG,
    FIREBLU,
    ROCKRED,
    BFALL,
    SFALL,
    WFALL,
    DBRAIN
};

class DoomPictureAnimationRangeUtil {
public:
    /// How long the engine shows each frame, in tics
    static constexpr int TICS_PER_FRAME = 8;
    /// The number of constants, as the length of Java's `values()`
    static constexpr int COUNT = 22;

    /**
    Whether its pictures are flats or wall textures
    */
    static bool isFlat(DoomPictureAnimationRange range);

    static const char* getFirstName(DoomPictureAnimationRange range);
    static const char* getLastName(DoomPictureAnimationRange range);

    /**
    @return the COUNT constants, in the order of Java's `values()`
    */
    static const DoomPictureAnimationRange* values();

    /**
    @return the name of the Java enum constant (i.e. "NUKAGE"), as Java's
    `DoomPictureAnimationRange.name()`
    */
    static const char* name(DoomPictureAnimationRange range);

private:
    DoomPictureAnimationRangeUtil();
};

#endif
