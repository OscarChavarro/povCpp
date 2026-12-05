#ifndef __TEST_RECORDING_GUI_VIEWER__
#define __TEST_RECORDING_GUI_VIEWER__

#include <string>
#include <vector>

#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"

/// A viewer that writes down each command it receives, in order
class RecordingGuiViewer : public GuiViewerController {
  private:
    std::vector<std::string> calls;

  public:
    void selectElement(const java::String& elementName, const java::String& type) override
    {
        calls.push_back(std::string("select ") + elementName.c_str() + " " + type.c_str());
    }

    void unselectAllElements() override
    {
        calls.push_back("unselect");
    }

    const std::vector<std::string>& getCalls() const
    {
        return calls;
    }
};

#endif
