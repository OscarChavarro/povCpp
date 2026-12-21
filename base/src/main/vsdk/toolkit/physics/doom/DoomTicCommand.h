#ifndef __VSDK_DOOM_TIC_COMMAND__
#define __VSDK_DOOM_TIC_COMMAND__

#include "vsdk/toolkit/environment/scene/WalkCommand.h"

/**
What the player of the Doom engine asks for in a tic (a ticcmd_t): the walk
of WalkCommand (the move forward and to the right, in the units of the engine,
0x19 walking and 0x32 running, and the turn to the left, in the high 16 bits of
an angle) and the buttons held. The walk moves the player (DoomPlayerMotion);
the buttons act on the things of the map (the weapons, the doors, the
switches), which are not modeled yet, so they are only kept.

C++ port of Java's `vsdk.toolkit.physics.doom.DoomTicCommand`.
*/
class DoomTicCommand : public WalkCommand
{
  public:
    /// BT_ATTACK: fire the weapon
    static constexpr int ATTACK = 1;
    /// BT_USE: open the door, press the switch in front of the player
    static constexpr int USE = 2;
    /// BT_CHANGE: change to the weapon of the bits WEAPON_MASK
    static constexpr int CHANGE = 4;
    static constexpr int WEAPON_MASK = 0x38;
    static constexpr int WEAPON_SHIFT = 3;
    /// BT_SPECIAL: the other bits are a special action (pause, save the game)
    static constexpr int SPECIAL = 0x80;

  private:
    int buttons;

  public:
    /**
    C++ port note: a command that asks for nothing, which java::ArrayList
    needs to hold commands
    */
    // Only used by ArrayList
    DoomTicCommand();
    DoomTicCommand(int inForwardMove, int inSideMove, int inAngleTurn, int inButtons);

    int getButtons() const;
    bool isAttacking() const;
    bool isUsing() const;
    bool isChangingWeapon() const;
    int getWeapon() const;
};

inline DoomTicCommand::DoomTicCommand()
    : WalkCommand(), buttons(0)
{
}

inline DoomTicCommand::DoomTicCommand(int inForwardMove, int inSideMove, int inAngleTurn, int inButtons)
    : WalkCommand(inForwardMove, inSideMove, inAngleTurn), buttons(inButtons)
{
}

inline int DoomTicCommand::getButtons() const
{
    return buttons;
}

inline bool DoomTicCommand::isAttacking() const
{
    return (buttons & SPECIAL) == 0 && (buttons & ATTACK) != 0;
}

inline bool DoomTicCommand::isUsing() const
{
    return (buttons & SPECIAL) == 0 && (buttons & USE) != 0;
}

inline bool DoomTicCommand::isChangingWeapon() const
{
    return (buttons & SPECIAL) == 0 && (buttons & CHANGE) != 0;
}

/**
The weapon asked for by isChangingWeapon(), from 0 (the fist)
*/
inline int DoomTicCommand::getWeapon() const
{
    return (buttons & WEAPON_MASK) >> WEAPON_SHIFT;
}

#endif
