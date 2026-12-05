#ifndef __GUI_VIEWER_COMMAND_QUEUE__
#define __GUI_VIEWER_COMMAND_QUEUE__

#include "java/util/ArrayList.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"

class GuiViewerController;

/**
The commands for a `GuiViewerController` that arrived from a transport
(`GuiViewerCommandFilePoller`, `SocketGuiViewerCommandReceiver`) and wait
for the thread that draws the viewer, which applies them once per frame with
`applyPending`. A transport may push from its own thread, so the queue is
locked.

C++ port of Java's `vsdk.toolkit.gui.controllers.GuiViewerCommandQueue`.
C++ port notes: the queue keeps copies of the commands, and its lock is a
`java::ReentrantLock` (Java: `synchronized`); a null pointer given to `push`
is ignored, as Java ignores null.
*/
class GuiViewerCommandQueue {
private:
    java::ArrayList<GuiViewerCommand> pending;
    mutable java::ReentrantLock lock;

    GuiViewerCommandQueue(const GuiViewerCommandQueue& other);
    GuiViewerCommandQueue& operator=(const GuiViewerCommandQueue& other);

public:
    GuiViewerCommandQueue();
    ~GuiViewerCommandQueue();

    /// Adds a command after the ones waiting
    void push(const GuiViewerCommand& command);

    /// Adds a copy of the command after the ones waiting; null is ignored
    void push(const GuiViewerCommand* command);

    /// The number of commands waiting
    int size() const;

    bool isEmpty() const;

    /**
    Applies the commands waiting, in the order they were pushed, and removes
    them. Commands pushed while they are applied wait for the next call.
    @return how many commands were applied
    */
    int applyPending(GuiViewerController* controller);
};

#endif
