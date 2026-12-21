#ifndef __GUI_VIEWER_REQUEST_FILE_WRITER__
#define __GUI_VIEWER_REQUEST_FILE_WRITER__

#include "java/io/File.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerListener.h"

class GuiViewerRequest;

/**
The `GuiViewerListener` of a host in another process: it appends each
request of the viewer to an NDJSON file as a `GuiViewerRequest` line, which
the host polls, as the viewer polls the commands of the host with
`GuiViewerCommandFilePoller`. The file is opened, written and closed for
each request, so the host reads complete lines; it needs no threads nor
network, so it works on every platform of Vitral.

An error writing the file gives a warning in `Logger`, never an exception:
the viewer goes on without its host.

C++ port of Java's `vsdk.toolkit.gui.controllers.GuiViewerRequestFileWriter`.
*/
class GuiViewerRequestFileWriter : public GuiViewerListener {
private:
    java::File file;

    void warn(const GuiViewerRequest& request, const char* reason) const;

public:
    explicit GuiViewerRequestFileWriter(const java::File& file);

    /// Appends the line of a request, with its `\n`, to the file
    void write(const GuiViewerRequest& request);

    void unselectAllElementsRequested() override;

    void selectElementRequested(const java::String& elementName,
                                const java::String& type) override;
};

#endif
