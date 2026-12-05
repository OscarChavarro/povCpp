#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "RecordingGuiViewer.h"

/*
C++ counterpart of Java's `GuiViewerCommandQueueTest`: the commands that
wait for the thread that draws a viewer.
*/

TEST(GuiViewerCommandQueueTest, given_pushedCommands_when_applied_then_theyRunInOrderOnce)
{
    // 1. Arrange
    GuiViewerCommandQueue queue;
    RecordingGuiViewer viewer;
    queue.push(GuiViewerCommand::selectElement("md2.triangles[1]", "int[][]"));
    queue.push(GuiViewerCommand::unselectAllElements());
    queue.push(GuiViewerCommand::selectElement("md2.glCommands[2]", "Md2GlCommand"));

    // Action
    int applied = queue.applyPending(&viewer);
    int appliedAgain = queue.applyPending(&viewer);

    // Assert
    EXPECT_EQ(3, applied);
    EXPECT_EQ(0, appliedAgain);
    EXPECT_TRUE(queue.isEmpty());
    EXPECT_EQ(std::vector<std::string>({"select md2.triangles[1] int[][]", "unselect",
                                        "select md2.glCommands[2] Md2GlCommand"}),
              viewer.getCalls());
}
