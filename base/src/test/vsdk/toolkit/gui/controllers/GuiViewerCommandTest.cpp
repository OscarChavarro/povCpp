#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "RecordingGuiViewer.h"

/*
C++ counterpart of Java's `GuiViewerCommandTest`: the NDJSON lines of the
commands of a host to a viewer, shared by every port of Vitral.
*/

TEST(GuiViewerCommandTest, given_aSelectCommand_when_writtenAndRead_then_itIsTheSameCommand)
{
    // 1. Arrange
    GuiViewerCommand command = GuiViewerCommand::selectElement("md2.triangles.triangle[66]", "int[][]");

    // Action
    java::String line = command.toJson();
    GuiViewerCommand* read = GuiViewerCommand::fromJson(line);

    // Assert
    EXPECT_STREQ("{\"command\":\"selectElement\","
                 "\"elementName\":\"md2.triangles.triangle[66]\","
                 "\"type\":\"int[][]\"}",
                 line.c_str());
    ASSERT_NE(nullptr, read);
    EXPECT_TRUE(read->equals(command));
    EXPECT_STREQ(GuiViewerCommand::SELECT_ELEMENT, read->getCommand().c_str());
    EXPECT_STREQ("md2.triangles.triangle[66]", read->getElementName().c_str());
    EXPECT_STREQ("int[][]", read->getType().c_str());
    delete read;
}

TEST(GuiViewerCommandTest, given_anUnselectCommand_when_writtenAndRead_then_itIsTheSameCommand)
{
    // 1. Arrange
    GuiViewerCommand command = GuiViewerCommand::unselectAllElements();

    // Action
    java::String line = command.toJson();
    GuiViewerCommand* read = GuiViewerCommand::fromJson(line);

    // Assert
    EXPECT_STREQ("{\"command\":\"unselectAllElements\"}", line.c_str());
    ASSERT_NE(nullptr, read);
    EXPECT_TRUE(read->equals(command));
    EXPECT_STREQ(GuiViewerCommand::UNSELECT_ALL_ELEMENTS, read->getCommand().c_str());
    // C++ port note: empty where Java gives null
    EXPECT_TRUE(read->getElementName().isEmpty());
    EXPECT_TRUE(read->getType().isEmpty());
    delete read;
}

TEST(GuiViewerCommandTest, given_malformedLines_when_read_then_theyGiveNull)
{
    // 1. Arrange
    const char* lines[] = {
        "",
        "not json",
        "[\"selectElement\"]",
        "{\"command\":\"selectElement\"",
        "{\"elementName\":\"md2\",\"type\":\"Md2Mesh\"}",
        "{\"command\":\"zoom\"}",
        "{\"command\":5}",
        "{\"command\":\"selectElement\",\"type\":\"int[][]\"}",
        "{\"command\":\"selectElement\",\"elementName\":\"md2\"}",
        "{\"command\":\"selectElement\",\"elementName\":7,\"type\":\"x\"}"
    };

    for ( const char* line : lines ) {
        // Action
        GuiViewerCommand* read = GuiViewerCommand::fromJson(line);

        // Assert
        EXPECT_EQ(nullptr, read) << line;
        delete read;
    }
}

TEST(GuiViewerCommandTest, given_commands_when_appliedToAController_then_eachCallsItsMethod)
{
    // 1. Arrange
    RecordingGuiViewer viewer;

    // Action
    GuiViewerCommand::selectElement("md2.glCommands[3]", "Md2GlCommand").applyTo(&viewer);
    GuiViewerCommand::unselectAllElements().applyTo(&viewer);

    // Assert
    EXPECT_EQ(std::vector<std::string>({"select md2.glCommands[3] Md2GlCommand", "unselect"}),
              viewer.getCalls());
}
