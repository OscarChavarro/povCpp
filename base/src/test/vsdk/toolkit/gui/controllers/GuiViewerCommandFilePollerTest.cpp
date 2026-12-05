#include <cstdio>
#include <string>
#include <vector>

#include <unistd.h>

#include <gtest/gtest.h>

#include "java/io/File.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "RecordingGuiViewer.h"

/*
C++ counterpart of Java's `GuiViewerCommandFilePollerTest`: the commands a
host appends to an NDJSON file.
*/
namespace {

std::string path(const char* name)
{
    return testing::TempDir() + "guiViewerCommands_" + name + "_" + std::to_string((long)getpid()) +
           ".ndjson";
}

void append(const std::string& path, const java::String& text)
{
    FILE* out = std::fopen(path.c_str(), "ab");
    ASSERT_NE(nullptr, out);
    std::fwrite(text.c_str(), 1, (size_t)text.length(), out);
    std::fclose(out);
}

}

TEST(GuiViewerCommandFilePollerTest, given_completeLines_when_polled_then_theirCommandsArePushedInOrder)
{
    // 1. Arrange
    std::string file = path("complete");
    std::remove(file.c_str());
    GuiViewerCommandQueue queue;
    RecordingGuiViewer viewer;
    GuiViewerCommandFilePoller poller(java::File(file.c_str()));
    int beforeTheFile = poller.poll(&queue);
    append(file, GuiViewerCommand::selectElement("md2.triangles.triangle[66]", "int[][]").toJson() + "\n" +
                     "not a command\n" + GuiViewerCommand::unselectAllElements().toJson() + "\n");

    // Action
    int pushed = poller.poll(&queue);
    std::remove(file.c_str());

    // Assert
    EXPECT_EQ(0, beforeTheFile);
    EXPECT_EQ(2, pushed);
    EXPECT_EQ(2, queue.applyPending(&viewer));
    EXPECT_EQ(std::vector<std::string>({"select md2.triangles.triangle[66] int[][]", "unselect"}),
              viewer.getCalls());
}

TEST(GuiViewerCommandFilePollerTest, given_aPartialLastLine_when_polled_then_itWaitsForTheNextPoll)
{
    // 1. Arrange
    std::string file = path("partial");
    std::remove(file.c_str());
    java::String line = GuiViewerCommand::selectElement("md2.glCommands[5]", "Md2GlCommand").toJson();
    GuiViewerCommandQueue queue;
    RecordingGuiViewer viewer;
    GuiViewerCommandFilePoller poller(java::File(file.c_str()));
    append(file, GuiViewerCommand::unselectAllElements().toJson() + "\n" + line.substring(0, 20));

    // Action
    int first = poller.poll(&queue);
    append(file, line.substring(20) + "\n");
    int second = poller.poll(&queue);
    std::remove(file.c_str());

    // Assert
    EXPECT_EQ(1, first);
    EXPECT_EQ(1, second);
    EXPECT_EQ(2, queue.applyPending(&viewer));
    EXPECT_EQ(std::vector<std::string>({"unselect", "select md2.glCommands[5] Md2GlCommand"}), viewer.getCalls());
}
