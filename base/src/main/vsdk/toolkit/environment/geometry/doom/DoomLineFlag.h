#ifndef __DOOM_LINE_FLAG__
#define __DOOM_LINE_FLAG__

/**
The flags of a record of the LINEDEFS lump (DoomLine::getFlags) that the engine itself uses; each one is a bit. The
other bits are kept in the number, and each game gives them a meaning.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomLineFlag`.
C++ port note: the Java enum field `mask` and the method `isIn` are the methods of `DoomLineFlagUtil` (the convention
of the C++ port for Java enums, see `DoomMapThingTypeUtil`).
*/
enum class DoomLineFlag {
    /// It blocks the moves
    BLOCKS,
    /// It blocks the moves of the monsters
    BLOCKS_MONSTERS,
    /// It has two sides
    TWO_SIDED,
    /// Its upper texture hangs from the ceiling of its front sector
    UPPER_TEXTURE_UNPEGGED,
    /// Its lower texture (or its middle texture) is placed from the bottom
    LOWER_TEXTURE_UNPEGGED,
    /// The automap shows it as a wall of one side (the secret doors, ML_SECRET)
    SECRET
};

class DoomLineFlagUtil {
public:
    /**
    The bit of the flag in the flags of a line
    */
    static int getMask(DoomLineFlag flag)
    {
        switch ( flag ) {
          case DoomLineFlag::BLOCKS: return 1;
          case DoomLineFlag::BLOCKS_MONSTERS: return 2;
          case DoomLineFlag::TWO_SIDED: return 4;
          case DoomLineFlag::UPPER_TEXTURE_UNPEGGED: return 8;
          case DoomLineFlag::LOWER_TEXTURE_UNPEGGED: return 16;
          case DoomLineFlag::SECRET: default: return 32;
        }
    }

    /**
    Whether the flags of a line have this one
    */
    static bool isIn(DoomLineFlag flag, int flags)
    {
        return (flags & getMask(flag)) != 0;
    }

private:
    DoomLineFlagUtil() {}
};

#endif
