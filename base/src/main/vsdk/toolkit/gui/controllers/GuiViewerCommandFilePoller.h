#ifndef __GUI_VIEWER_COMMAND_FILE_POLLER__
#define __GUI_VIEWER_COMMAND_FILE_POLLER__

#include "java/io/File.h"

class GuiViewerCommandQueue;

/**
Reads the `GuiViewerCommand` lines a host appends to an NDJSON file: each
`poll` reads the complete lines written since the previous one and pushes
their commands into a queue. A last line without its `\n` is still being
written, so it waits for the next poll. It needs no threads nor network, so
it works on every platform of Vitral.

A missing file has no commands yet. A file shorter than what was already
read was written again from its start, and is read again from it.

C++ port of Java's `vsdk.toolkit.gui.controllers.GuiViewerCommandFilePoller`.
*/
class GuiViewerCommandFilePoller {
private:
    java::File file;
    long consumedBytes;

public:
    explicit GuiViewerCommandFilePoller(const java::File& file);

    const java::File& getFile() const;

    /// The bytes of the file read so far, up to the end of a line
    long getConsumedBytes() const;

    /**
    Pushes into the queue the commands of the complete lines appended to the
    file since the previous poll. Malformed lines are skipped (see
    `GuiViewerCommand::fromJson`).
    @return how many commands were pushed
    @throws java::IOException when the file exists but cannot be read
    */
    int poll(GuiViewerCommandQueue* queue);
};

#endif
