#ifndef __VSDK_WALK_COMMAND_SOURCE__
#define __VSDK_WALK_COMMAND_SOURCE__

class WalkCommand;

/**
Where the commands of the tics of the one who walks in a scene come from when
they do not come from the keys and the mouse, such as a recorded walk (the demo
of a game): one command for each tic, in order.

C++ port of Java's `vsdk.toolkit.environment.scene.WalkCommandSource`. C++
port note: Java declares an interface; here it is an abstract class.
*/
class WalkCommandSource
{
  public:
    virtual ~WalkCommandSource()
    {
    }

    /**
    @return the command of the next tic, kept by the source, or nullptr when
    there are no more
    */
    virtual const WalkCommand *nextCommand() = 0;
};

#endif
