#include "vsdk/toolkit/physics/doom/DoomDemo.h"
#include "vsdk/toolkit/physics/doom/DoomDemoPlayback.h"

DoomDemoPlayback::DoomDemoPlayback(const DoomDemo *inDemo)
    : demo(inDemo), playerIndex(inDemo->getPlayerIndex(inDemo->getConsolePlayer())), tic(0)
{
}

const WalkCommand *DoomDemoPlayback::nextCommand()
{
    if (tic >= demo->getTicCount())
    {
        return nullptr;
    }
    return &demo->getCommand(tic++, playerIndex);
}

const DoomDemo *DoomDemoPlayback::getDemo() const
{
    return demo;
}

/**
The tic of the next command: the tics played
*/
int DoomDemoPlayback::getTic() const
{
    return tic;
}

bool DoomDemoPlayback::isFinished() const
{
    return tic >= demo->getTicCount();
}
