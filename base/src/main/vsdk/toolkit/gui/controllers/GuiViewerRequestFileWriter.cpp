#include <cstdio>

#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequest.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequestFileWriter.h"

GuiViewerRequestFileWriter::GuiViewerRequestFileWriter(const java::File& file)
    : file(file)
{
}

void GuiViewerRequestFileWriter::write(const GuiViewerRequest& request)
{
    const java::String line = request.toJson() + "\n";
    FILE* out = std::fopen(file.getPath().c_str(), "ab");
    if ( out == nullptr ) {
        warn(request, "the file cannot be opened");
        return;
    }
    const size_t length = static_cast<size_t>(line.length());
    const bool written = std::fwrite(line.c_str(), 1, length, out) == length;
    const bool closed = std::fclose(out) == 0;
    if ( !written || !closed ) {
        warn(request, "the line cannot be written");
    }
}

void GuiViewerRequestFileWriter::unselectAllElementsRequested()
{
    write(GuiViewerRequest::unselectAllElementsRequested());
}

void GuiViewerRequestFileWriter::selectElementRequested(
    const java::String& elementName, const java::String& type)
{
    write(GuiViewerRequest::selectElementRequested(elementName, type));
}

void GuiViewerRequestFileWriter::warn(const GuiViewerRequest& request,
                                      const char* reason) const
{
    Logger::reportMessage(java::String(), Logger::WARNING,
        "GuiViewerRequestFileWriter.write",
        java::String("Cannot write the request ") + request.toJson() +
        " to " + file.getPath() + ": " + reason);
}
