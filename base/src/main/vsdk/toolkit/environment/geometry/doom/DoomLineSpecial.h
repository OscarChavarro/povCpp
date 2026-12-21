#ifndef __DOOM_LINE_SPECIAL__
#define __DOOM_LINE_SPECIAL__

/**
The specials of a record of the LINEDEFS lump (DoomLine::getSpecial) that change how the line is drawn without any action
of the player. The other ones (doors, lifts, exits...) are kept in the number, and each game gives them a meaning.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomLineSpecial`.
C++ port note: the Java enum field `number` and the method `isSpecial` are the methods of `DoomLineSpecialUtil` (the
convention of the C++ port for Java enums, see `DoomLineFlagUtil`).
*/
enum class DoomLineSpecial {
    /// The textures of its front side move one texel to the left in each tic
    SCROLL_FRONT_SIDE
};

class DoomLineSpecialUtil {
public:
    /**
    The number of the special in the line
    */
    static int getNumber(DoomLineSpecial lineSpecial)
    {
        switch ( lineSpecial ) {
          case DoomLineSpecial::SCROLL_FRONT_SIDE: default: return 48;
        }
    }

    /**
    Whether the special of a line is this one
    */
    static bool isSpecial(DoomLineSpecial lineSpecial, int special)
    {
        return special == getNumber(lineSpecial);
    }

private:
    DoomLineSpecialUtil() {}
};

#endif
