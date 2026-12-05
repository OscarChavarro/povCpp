#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"

/*
C++ counterpart of Java's `GuiViewerControllerTest`: the default commands of
a viewer controller do nothing, and a viewer overrides only the ones it
understands.
*/
namespace {

class IgnoringViewer : public GuiViewerController {
};

class RecordingViewer : public GuiViewerController {
  private:
    std::vector<std::string> calls;

  public:
    void selectElement(const java::String& elementName, const java::String& type) override
    {
        calls.push_back(std::string("select ") + elementName.c_str() + " " + type.c_str());
    }

    const std::vector<std::string>& getCalls() const
    {
        return calls;
    }
};

}

TEST(GuiViewerControllerTest, given_aViewerThatOverridesNothing_when_commandsArrive_then_theyAreIgnored)
{
    // 1. Arrange
    IgnoringViewer viewer;
    GuiViewerController* controller = &viewer;

    // Action / Assert
    EXPECT_NO_THROW({
        controller->selectElement("md2.glCommands.glCommand[5]", "Md2GlCommand");
        controller->unselectAllElements();
    });
}

TEST(GuiViewerControllerTest, given_aViewerThatOverridesSelect_when_commandsArrive_then_onlySelectIsHandled)
{
    // 1. Arrange
    RecordingViewer viewer;
    GuiViewerController* controller = &viewer;

    // Action
    controller->selectElement("md2.triangles.triangle[66]", "int[][]");
    controller->unselectAllElements();

    // Assert
    EXPECT_EQ(std::vector<std::string>({"select md2.triangles.triangle[66] int[][]"}), viewer.getCalls());
}
