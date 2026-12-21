#ifndef __VSDK_WALK_COMMAND__
#define __VSDK_WALK_COMMAND__

/**
What the one who walks in a scene asks for in a tic (SceneWalker::tic): the move forward and to the right, from
-MAXIMUM_MOVE to MAXIMUM_MOVE (the units of Doom: 0x19 walking and 0x32 running), and the turn to the left, in
1/65536 of a turn. Only the walk: what the one who walks does to the things of the scene is not a part of it.
*/
class WalkCommand
{
  public:
    /// The largest move of a command, forward and sideways
    static constexpr int MAXIMUM_MOVE = 0x32;

  private:
    int forwardMove;
    int sideMove;
    int turn;

  public:
    WalkCommand();
    WalkCommand(int inForwardMove, int inSideMove, int inTurn);

    int getForwardMove() const;
    int getSideMove() const;
    int getTurn() const;
};

/**
A command that asks for nothing
*/
inline WalkCommand::WalkCommand()
    : forwardMove(0), sideMove(0), turn(0)
{
}

inline WalkCommand::WalkCommand(int inForwardMove, int inSideMove, int inTurn)
    : forwardMove(inForwardMove), sideMove(inSideMove), turn(inTurn)
{
}

inline int WalkCommand::getForwardMove() const
{
    return forwardMove;
}

inline int WalkCommand::getSideMove() const
{
    return sideMove;
}

inline int WalkCommand::getTurn() const
{
    return turn;
}

#endif
