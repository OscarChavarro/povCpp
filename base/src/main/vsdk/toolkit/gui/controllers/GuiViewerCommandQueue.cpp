#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"

GuiViewerCommandQueue::GuiViewerCommandQueue() : pending(), lock()
{
}

GuiViewerCommandQueue::~GuiViewerCommandQueue()
{
}

void GuiViewerCommandQueue::push(const GuiViewerCommand& command)
{
    lock.lock();
    pending.add(command);
    lock.unlock();
}

void GuiViewerCommandQueue::push(const GuiViewerCommand* command)
{
    if ( command != nullptr ) {
        push(*command);
    }
}

int GuiViewerCommandQueue::size() const
{
    lock.lock();
    int count = (int)pending.size();
    lock.unlock();
    return count;
}

bool GuiViewerCommandQueue::isEmpty() const
{
    lock.lock();
    bool empty = pending.isEmpty();
    lock.unlock();
    return empty;
}

int GuiViewerCommandQueue::applyPending(GuiViewerController* controller)
{
    java::ArrayList<GuiViewerCommand> commands;

    lock.lock();
    if ( pending.isEmpty() ) {
        lock.unlock();
        return 0;
    }
    commands = pending;
    pending.clear();
    lock.unlock();
    for ( long i = 0; i < commands.size(); i++ ) {
        commands.get(i).applyTo(controller);
    }
    return (int)commands.size();
}
