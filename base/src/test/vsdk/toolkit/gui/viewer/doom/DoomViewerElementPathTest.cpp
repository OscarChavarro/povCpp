#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerBlockGridSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerColorMapSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerDemoSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLeafSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPaletteSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerThingSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerVertexSelection.h"

/*
C++ counterpart of Java's `DoomViewerElementPathTest`: the element paths of
the palettes of a WAD (`doc/assetViewerContract.md`). C++ port note: the
selections are deleted after their checks, and an empty string stands for
the null of Java.
*/
namespace {

/// The lump, palette and color of the selection of a path, or "null"
java::String parse(const char* elementName, const char* type)
{
    DoomViewerPaletteSelection* selection = DoomViewerElementPath::paletteOf(elementName, type);
    if ( selection == nullptr ) {
        return "null";
    }
    java::String text = selection->getLump() + " " +
        java::String::valueOf(static_cast<long>(selection->getPalette())) + " " +
        java::String::valueOf(static_cast<long>(selection->getColor()));
    delete selection;
    return text;
}

/// The lump, block, list and word of the BLOCKMAP selection of a path, or "null"
java::String blockGridOf(const java::String& elementName, const char* type)
{
    DoomViewerBlockGridSelection* selection = DoomViewerElementPath::blockGridOf(elementName, type);
    if ( selection == nullptr ) {
        return "null";
    }
    java::String text = selection->getLump() + " " + java::String::valueOf(selection->getBlock()) + " " +
        java::String::valueOf(selection->getList()) + " " + java::String::valueOf(selection->getWord());
    delete selection;
    return text;
}

/// Whether the path names a light map (the selection, owned here, is deleted)
bool namesAColorMap(const char* elementName, const char* type)
{
    DoomViewerColorMapSelection* selection = DoomViewerElementPath::colorMapOf(elementName, type);
    const bool named = selection != nullptr;
    delete selection;
    return named;
}

/// Whether the path names a demo (the selection, owned here, is deleted)
bool namesADemo(const char* elementName, const char* type)
{
    DoomViewerDemoSelection* selection = DoomViewerElementPath::demoOf(elementName, type);
    const bool named = selection != nullptr;
    delete selection;
    return named;
}

/// Whether the path names things of a map (the selection, owned here, is deleted)
bool namesThings(const char* elementName, const char* type)
{
    DoomViewerThingSelection* selection = DoomViewerElementPath::thingOf(elementName, type);
    const bool named = selection != nullptr;
    delete selection;
    return named;
}

}

TEST(DoomViewerElementPathTest, given_lumpOfPalettes_when_parsed_then_itsFirstPalette)
{
    // 1. Arrange
    const char* elementName = "wad.contents.PLAYPAL";

    // Action
    java::String selection = parse(elementName, "RGBColorPalette[]");
    java::String otherLump = parse("wad.contents.COLORMAP", "DoomColorMaps");

    // Assert
    EXPECT_STREQ(selection.c_str(), "PLAYPAL 0 -1");
    EXPECT_STREQ(otherLump.c_str(), "null");
}

TEST(DoomViewerElementPathTest, given_paletteAndColor_when_parsed_then_theirIndexes)
{
    // 1. Arrange
    const char* palette = "wad.contents.PLAYPAL.palette[3]";
    const char* color = "wad.contents.PLAYPAL.palette[3].color[12]";
    const char* component = "wad.contents.PLAYPAL.palette[3].color[12].red";

    // Action
    DoomViewerPaletteSelection* selection = DoomViewerElementPath::paletteOf(palette, "RGBColorPalette");

    // Assert
    ASSERT_NE(selection, nullptr);
    EXPECT_STREQ(selection->getPaletteName().c_str(), "palette[3]");
    delete selection;
    EXPECT_STREQ(parse(palette, "RGBColorPalette").c_str(), "PLAYPAL 3 -1");
    EXPECT_STREQ(parse(color, "RGBPixel").c_str(), "PLAYPAL 3 12");
    EXPECT_STREQ(parse(component, "UINT8").c_str(), "PLAYPAL 3 12");
}

TEST(DoomViewerElementPathTest, given_otherPaths_when_parsed_then_nothing)
{
    // 1. Arrange
    const char* paths[] = {
        "wad", "wad.header", "md2.contents.PLAYPAL.palette[0]", "wad.contents.Levels.E1M1.things[3]",
        "wad.contents.PLAYPAL.palette[x]", "wad.contents.PLAYPAL.palette[0].pixel[1]",
        "wad.contents.PLAYPAL.palette[99999999999]"
    };

    // Action and assert
    for ( const char* path : paths ) {
        EXPECT_STREQ(parse(path, "RGBColorPalette").c_str(), "null") << path;
    }
}

TEST(DoomViewerElementPathTest, given_lumpOfLightMapsAndMap_when_parsed_then_theirMaps)
{
    // 1. Arrange
    const char* lump = "wad.contents.COLORMAP";
    const char* map = "wad.contents.COLORMAP.colorMap[32]";

    // Action
    DoomViewerColorMapSelection* first = DoomViewerElementPath::colorMapOf(lump, "DoomColorMaps");
    DoomViewerColorMapSelection* selected = DoomViewerElementPath::colorMapOf(map, "DoomColorMap");

    // Assert
    ASSERT_NE(first, nullptr);
    ASSERT_NE(selected, nullptr);
    EXPECT_STREQ(first->getLump().c_str(), "COLORMAP");
    EXPECT_EQ(first->getMap(), 0);
    EXPECT_EQ(selected->getMap(), 32);
    EXPECT_STREQ(selected->getMapName().c_str(), "colorMap[32]");
    delete first;
    delete selected;
    EXPECT_FALSE(namesAColorMap(lump, "RGBColorPalette[]"));
    EXPECT_FALSE(namesAColorMap("wad.contents.PLAYPAL.palette[0]", "RGBColorPalette"));
    EXPECT_FALSE(namesAColorMap("wad.contents.COLORMAP.colorMap[x]", "DoomColorMap"));
    EXPECT_STREQ(parse(map, "DoomColorMap").c_str(), "null");
}

TEST(DoomViewerElementPathTest, given_lumpOfTextScreen_when_parsed_then_itsLump)
{
    // Arrange
    const char* lump = "wad.contents.GUI.ENDOOM";

    // Action
    java::String screen = DoomViewerElementPath::textScreenOf(lump, "DoomTextScreen");

    // Assert
    EXPECT_STREQ(screen.c_str(), "ENDOOM");
    EXPECT_TRUE(DoomViewerElementPath::textScreenOf(lump, "textScreen").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textScreenOf("wad.contents.GUI.ENDOOM.cell[0]", "DoomTextScreen").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textScreenOf("map.contents.GUI.ENDOOM", "DoomTextScreen").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textScreenOf("wad.contents.ENDOOM", "DoomTextScreen").isEmpty());
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.GUI.ENDOOM").c_str(), "ENDOOM");
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.HUD.STFST01.column[3]").c_str(), "STFST01");
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.FONT.STCFN065").c_str(), "STCFN065");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.contents.GUI").isEmpty());
    EXPECT_FALSE(namesAColorMap(lump, "DoomTextScreen"));
}

TEST(DoomViewerElementPathTest, given_demoAndItsCommands_when_parsed_then_theDemoFromTheCommand)
{
    // Arrange
    const char* lump = "wad.contents.Demos.DEMO1";
    const char* field = "wad.contents.Demos.DEMO1.commands.command[42].forwardMove";

    // Action
    DoomViewerDemoSelection* whole = DoomViewerElementPath::demoOf(lump, "DoomDemo");
    DoomViewerDemoSelection* command = DoomViewerElementPath::demoOf(field, "int8");

    // Assert
    ASSERT_NE(whole, nullptr);
    ASSERT_NE(command, nullptr);
    EXPECT_STREQ(whole->getLump().c_str(), "DEMO1");
    EXPECT_EQ(whole->getCommand(), -1);
    EXPECT_STREQ(command->getLump().c_str(), "DEMO1");
    EXPECT_EQ(command->getCommand(), 42);
    delete whole;
    delete command;
    EXPECT_FALSE(namesADemo(lump, "bytes"));
    EXPECT_FALSE(namesADemo("wad.contents.Demos.DEMO1.skill", "uint8"));
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.Demos.DEMO1.skill").c_str(), "DEMO1");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.header").isEmpty());
}

TEST(DoomViewerElementPathTest, given_commandsArray_when_parsed_then_theDemoPlaying)
{
    // Arrange
    const char* commands = "wad.contents.Demos.DEMO1.commands";

    // Action
    DoomViewerDemoSelection* selection = DoomViewerElementPath::demoOf(commands, "DoomTicCommand[]");

    // Assert
    ASSERT_NE(selection, nullptr);
    EXPECT_STREQ(selection->getLump().c_str(), "DEMO1");
    EXPECT_EQ(selection->getCommand(), -1);
    delete selection;
    EXPECT_FALSE(namesADemo(commands, "bytes"));
    EXPECT_FALSE(namesADemo("wad.contents.Demos.DEMO1.endMarker", "DoomTicCommand[]"));
}

TEST(DoomViewerElementPathTest, given_thingsOfAMap_when_parsed_then_allTheThingsOrOne)
{
    // Arrange
    const char* things = "wad.contents.Levels.E1M1.things";
    const char* field = "wad.contents.Levels.E1M1.things.thing[7].angle";

    // Action
    DoomViewerThingSelection* all = DoomViewerElementPath::thingOf(things, "DoomMapThing[]");
    DoomViewerThingSelection* one = DoomViewerElementPath::thingOf(field, "int16");

    // Assert
    ASSERT_NE(all, nullptr);
    ASSERT_NE(one, nullptr);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getThing(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getThing(), 7);
    delete all;
    delete one;
    EXPECT_FALSE(namesThings(things, "DoomMap"));
    EXPECT_FALSE(namesThings("wad.contents.Levels.E1M1", "DoomMapThing[]"));
    EXPECT_FALSE(namesThings("wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]", "Vector2Di"));
    EXPECT_STREQ(DoomViewerElementPath::lumpOf(field).c_str(), "E1M1");
}

TEST(DoomViewerElementPathTest, given_verticesOfAMap_when_parsed_then_allTheVerticesOrOne)
{
    // Arrange
    const char* vertices = "wad.contents.Levels.E1M1.Geometry.vertices";
    const char* field = "wad.contents.Levels.E1M1.Geometry.vertices.vertex[7].x";

    // Action
    DoomViewerVertexSelection* all = DoomViewerElementPath::vertexOf(vertices, "Vector2Di[]");
    DoomViewerVertexSelection* one = DoomViewerElementPath::vertexOf(field, "int16");

    // Assert
    ASSERT_NE(all, nullptr);
    ASSERT_NE(one, nullptr);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getVertex(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getVertex(), 7);
    delete all;
    delete one;
    EXPECT_EQ(DoomViewerElementPath::vertexOf(vertices, "DoomMap"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::vertexOf("wad.contents.Levels.E1M1", "Vector2Di[]"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::vertexOf("wad.contents.Levels.E1M1.things.thing[7]", "DoomMapThing"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::vertexOf("wad.contents.Levels.E1M1.vertices.vertex[7]", "Vector2Di"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::vertexOf("wad.contents.Levels.E1M1.Bsp2D.vertices.vertex[7]", "Vector2Di"), nullptr);
}

TEST(DoomViewerElementPathTest, given_linePaths_when_parsed_then_mapAndLine)
{
    // Arrange
    const char* lines = "wad.contents.Levels.E1M1.Geometry.lineDefs";
    const char* field = "wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7].flags";

    // Action
    DoomViewerLineSelection* all = DoomViewerElementPath::lineOf(lines, "DoomLine[]");
    DoomViewerLineSelection* one = DoomViewerElementPath::lineOf(field, "int16");

    // Assert
    ASSERT_NE(all, nullptr);
    ASSERT_NE(one, nullptr);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getLine(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getLine(), 7);
    delete all;
    delete one;
    EXPECT_EQ(DoomViewerElementPath::lineOf(lines, "DoomMap"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::lineOf("wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]", "Vector2Di"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::vertexOf(field, "int16"), nullptr);
}

TEST(DoomViewerElementPathTest, given_line_when_pathMade_then_lineOfGivesItBack)
{
    // Action
    const java::String path = DoomViewerElementPath::pathOfLine("E1M1", 7);
    DoomViewerLineSelection* selection = DoomViewerElementPath::lineOf(path, DoomViewerElementPath::LINE_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7]");
    ASSERT_NE(selection, nullptr);
    EXPECT_EQ(selection->getLine(), 7);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_vertex_when_pathMade_then_vertexOfGivesItBack)
{
    // Action
    const java::String path = DoomViewerElementPath::pathOfVertex("E1M1", 7);
    DoomViewerVertexSelection* selection =
        DoomViewerElementPath::vertexOf(path, DoomViewerElementPath::VERTEX_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]");
    ASSERT_NE(selection, nullptr);
    EXPECT_STREQ(selection->getLump().c_str(), "E1M1");
    EXPECT_EQ(selection->getVertex(), 7);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_lineSidePaths_when_parsed_then_mapAndSide)
{
    // Arrange
    const char* sides = "wad.contents.Levels.E1M1.Geometry.sideDefs";
    const char* field = "wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[7].sector";

    // Action
    DoomViewerLineSideSelection* all = DoomViewerElementPath::lineSideOf(sides, "DoomLineSide[]");
    DoomViewerLineSideSelection* one = DoomViewerElementPath::lineSideOf(field, "int16");

    // Assert
    ASSERT_NE(all, nullptr);
    ASSERT_NE(one, nullptr);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getLineSide(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getLineSide(), 7);
    delete all;
    delete one;
    EXPECT_EQ(DoomViewerElementPath::lineSideOf(sides, "DoomMap"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::lineSideOf("wad.contents.Levels.E1M1.Geometry.lineDefs.lineDef[7]", "DoomLine"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::lineOf(field, "int16"), nullptr);
}

TEST(DoomViewerElementPathTest, given_lineSide_when_pathMade_then_lineSideOfGivesItBack)
{
    // Action
    const java::String path = DoomViewerElementPath::pathOfLineSide("E1M1", 7);
    DoomViewerLineSideSelection* selection =
        DoomViewerElementPath::lineSideOf(path, DoomViewerElementPath::LINE_SIDE_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[7]");
    ASSERT_NE(selection, nullptr);
    EXPECT_EQ(selection->getLineSide(), 7);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_sectorPaths_when_parsed_then_mapAndSector)
{
    // Arrange
    const char* sectors = "wad.contents.Levels.E1M1.Geometry.sectors";
    const char* field = "wad.contents.Levels.E1M1.Geometry.sectors.sector[12].floorFlat";

    // Action
    DoomViewerSectorSelection* all = DoomViewerElementPath::sectorOf(sectors, "DoomSector[]");
    DoomViewerSectorSelection* one = DoomViewerElementPath::sectorOf(field, "string");

    // Assert
    ASSERT_NE(all, nullptr);
    ASSERT_NE(one, nullptr);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getSector(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getSector(), 12);
    delete all;
    delete one;
    EXPECT_EQ(DoomViewerElementPath::sectorOf(sectors, "DoomMap"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::sectorOf("wad.contents.Levels.E1M1.Geometry.sideDefs.sideDef[12]", "DoomLineSide"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::lineSideOf(field, "string"), nullptr);
}

TEST(DoomViewerElementPathTest, given_sector_when_pathMade_then_sectorOfGivesItBack)
{
    // Action
    const java::String path = DoomViewerElementPath::pathOfSector("E1M1", 12);
    DoomViewerSectorSelection* selection =
        DoomViewerElementPath::sectorOf(path, DoomViewerElementPath::SECTOR_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Geometry.sectors.sector[12]");
    ASSERT_NE(selection, nullptr);
    EXPECT_EQ(selection->getSector(), 12);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_nodePaths_when_parsed_then_mapAndNode)
{
    // Arrange
    const char* nodes = "wad.contents.Levels.E1M1.Bsp2D.nodes";
    const char* field = "wad.contents.Levels.E1M1.Bsp2D.nodes.node[237].partitionOrigin.x";

    // Action
    DoomViewerNodeSelection* all = DoomViewerElementPath::nodeOf(nodes, "DoomBspNode[]");
    DoomViewerNodeSelection* one = DoomViewerElementPath::nodeOf(field, "int16");

    // Assert
    ASSERT_NE(all, nullptr);
    ASSERT_NE(one, nullptr);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getNode(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getNode(), 237);
    delete all;
    delete one;
    EXPECT_EQ(DoomViewerElementPath::nodeOf(nodes, "DoomMap"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::nodeOf("wad.contents.Levels.E1M1.Geometry.sectors.sector[12]", "DoomSector"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::nodeOf("wad.contents.Levels.E1M1.nodes.node[56]", "DoomBspNode"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::sectorOf(field, "int16"), nullptr);
}

TEST(DoomViewerElementPathTest, given_node_when_pathMade_then_nodeOfGivesItBack)
{
    // Action
    const java::String path = DoomViewerElementPath::pathOfNode("E1M1", 237);
    DoomViewerNodeSelection* selection =
        DoomViewerElementPath::nodeOf(path, DoomViewerElementPath::NODE_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Bsp2D.nodes.node[237]");
    ASSERT_NE(selection, nullptr);
    EXPECT_EQ(selection->getNode(), 237);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_rejectPaths_when_parsed_then_onlyTheMatrixItselfNamesItsMap)
{
    // Arrange
    const char* reject = "wad.contents.Levels.E1M1.reject";

    // Action
    const java::String lump = DoomViewerElementPath::sectorReachRejectionOf(reject, "DoomSectorReachRejectionTable");

    // Assert
    EXPECT_STREQ(lump.c_str(), "E1M1");
    EXPECT_TRUE(DoomViewerElementPath::sectorReachRejectionOf(reject, "bytes").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::sectorReachRejectionOf("wad.contents.Levels.E1M1.reject.bits",
        "DoomSectorReachRejectionTable").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::sectorReachRejectionOf("wad.contents.Levels.E1M1.Geometry.reject",
        "DoomSectorReachRejectionTable").isEmpty());
    EXPECT_EQ(DoomViewerElementPath::sectorOf(reject, "DoomSectorReachRejectionTable"), nullptr);
}

TEST(DoomViewerElementPathTest, given_blockMapPaths_when_parsed_then_theGridABlockOrAListIsFound)
{
    // Arrange
    const java::String blockMap("wad.contents.Levels.E1M1.blockMap");

    // Assert: the lump, its parts and the header (deeper too) are the whole grid
    EXPECT_STREQ(blockGridOf(blockMap, "DoomLineBlockGrid").c_str(), "E1M1 -1 -1 -1");
    EXPECT_STREQ(blockGridOf(blockMap, "bytes").c_str(), "null");
    EXPECT_STREQ(blockGridOf(blockMap + ".header", "blockMapHeader").c_str(), "E1M1 -1 -1 -1");
    EXPECT_STREQ(blockGridOf(blockMap + ".header.origin.x", "").c_str(), "E1M1 -1 -1 -1");
    EXPECT_STREQ(blockGridOf(blockMap + ".offsets", "blockMapOffsets").c_str(), "E1M1 -1 -1 -1");
    EXPECT_STREQ(blockGridOf(blockMap + ".lists", "blockMapLists").c_str(), "E1M1 -1 -1 -1");
    // An offset is its block; a list is the list, and a word of it the list with the word
    EXPECT_STREQ(blockGridOf(blockMap + ".offsets.offset[37]", "").c_str(), "E1M1 37 -1 -1");
    EXPECT_STREQ(blockGridOf(blockMap + ".lists.list[5]", "blockMapList").c_str(), "E1M1 -1 5 -1");
    EXPECT_STREQ(blockGridOf(blockMap + ".lists.list[5].line[2]", "").c_str(), "E1M1 -1 5 2");
    // Anything else of the lump is nothing
    EXPECT_STREQ(blockGridOf(blockMap + ".offsets.list[5]", "").c_str(), "null");
    EXPECT_STREQ(blockGridOf(blockMap + ".lists.offset[5]", "").c_str(), "null");
    EXPECT_STREQ(blockGridOf(blockMap + ".lists.list[5].word[2]", "").c_str(), "null");
    EXPECT_STREQ(blockGridOf(blockMap + ".words", "").c_str(), "null");
    EXPECT_STREQ(blockGridOf("wad.contents.Levels.E1M1.reject", "DoomSectorReachRejectionTable").c_str(), "null");
}

TEST(DoomViewerElementPathTest, given_leafPaths_when_parsed_then_lumpAndLeafAreFound)
{
    // Arrange
    const char* leaves = "wad.contents.Levels.E1M1.Bsp2D.subSectors";
    const char* field = "wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[59].firstSeg";

    // Action
    DoomViewerLeafSelection* all = DoomViewerElementPath::leafOf(leaves, "DoomBspLeaf[]");
    DoomViewerLeafSelection* one = DoomViewerElementPath::leafOf(field, "int16");

    // Assert
    ASSERT_NE(all, nullptr);
    ASSERT_NE(one, nullptr);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getLeaf(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getLeaf(), 59);
    delete all;
    delete one;
    EXPECT_EQ(DoomViewerElementPath::leafOf(leaves, "DoomMap"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::leafOf("wad.contents.Levels.E1M1.Bsp2D.nodes.node[56]", "DoomBspNode"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::nodeOf(field, "int16"), nullptr);
}

TEST(DoomViewerElementPathTest, given_lineSegmentPaths_when_parsed_then_lumpAndLineSegmentAreFound)
{
    // Arrange
    const char* segs = "wad.contents.Levels.E1M1.Bsp2D.segs";
    const char* field = "wad.contents.Levels.E1M1.Bsp2D.segs.seg[202].offset";

    // Action
    DoomViewerLineSegmentSelection* all =
        DoomViewerElementPath::lineSegmentOf(segs, "DoomBspLineSegment[]");
    DoomViewerLineSegmentSelection* one =
        DoomViewerElementPath::lineSegmentOf(field, "int16");

    // Assert
    ASSERT_NE(all, nullptr);
    ASSERT_NE(one, nullptr);
    EXPECT_STREQ(all->getLump().c_str(), "E1M1");
    EXPECT_EQ(all->getLineSegment(), -1);
    EXPECT_STREQ(one->getLump().c_str(), "E1M1");
    EXPECT_EQ(one->getLineSegment(), 202);
    delete all;
    delete one;
    EXPECT_EQ(DoomViewerElementPath::lineSegmentOf(segs, "DoomMap"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::lineSegmentOf("wad.contents.Levels.E1M1.segs.seg[202]", "DoomBspLineSegment"),
              nullptr);
    EXPECT_EQ(DoomViewerElementPath::lineSegmentOf("wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[2]",
                                                   "DoomBspLeaf"),
              nullptr);
}

TEST(DoomViewerElementPathTest, given_lineSegment_when_pathMade_then_lineSegmentOfGivesItBack)
{
    // Action
    const java::String path = DoomViewerElementPath::pathOfLineSegment("E1M1", 202);
    DoomViewerLineSegmentSelection* selection =
        DoomViewerElementPath::lineSegmentOf(path, DoomViewerElementPath::LINE_SEGMENT_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Bsp2D.segs.seg[202]");
    ASSERT_NE(selection, nullptr);
    EXPECT_STREQ(selection->getLump().c_str(), "E1M1");
    EXPECT_EQ(selection->getLineSegment(), 202);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_leaf_when_pathMade_then_leafOfGivesItBack)
{
    // Action
    const java::String path = DoomViewerElementPath::pathOfLeaf("E1M1", 59);
    DoomViewerLeafSelection* selection =
        DoomViewerElementPath::leafOf(path, DoomViewerElementPath::LEAF_TYPE);

    // Assert
    EXPECT_STREQ(path.c_str(), "wad.contents.Levels.E1M1.Bsp2D.subSectors.subSector[59]");
    ASSERT_NE(selection, nullptr);
    EXPECT_EQ(selection->getLeaf(), 59);
    delete selection;
}

TEST(DoomViewerElementPathTest, given_pathsInFolders_when_parsed_then_theirLumpsWithoutTheFolder)
{
    // Arrange
    const char* map = "wad.contents.Levels.E1M3";
    const char* flat = "wad.contents.FlatTextures.FLOOR4_8";
    const char* wallPatch = "wad.contents.WallTextures.DOOR2_1";

    // Action
    const java::String mapLump = DoomViewerElementPath::lumpOf(map);
    const java::String flatLump = DoomViewerElementPath::lumpOf(flat);
    const java::String wallPatchLump = DoomViewerElementPath::lumpOf(wallPatch);

    // Assert
    EXPECT_STREQ(mapLump.c_str(), "E1M3");
    EXPECT_STREQ(flatLump.c_str(), "FLOOR4_8");
    EXPECT_STREQ(wallPatchLump.c_str(), "DOOR2_1");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.contents.Levels").isEmpty());
    EXPECT_FALSE(namesThings("wad.contents.E1M1.things", "DoomMapThing[]"));
    EXPECT_EQ(DoomViewerElementPath::vertexOf("wad.contents.E1M1.Geometry.vertices", "Vector2Di[]"), nullptr);
    EXPECT_FALSE(namesThings("wad.contents.FlatTextures.E1M1.things", "DoomMapThing[]"));
}

TEST(DoomViewerElementPathTest, given_pathsOfTextures_when_parsed_then_theLumpOfTheTexture)
{
    // Action and assert: a flat, a patch of the walls, a sprite, a picture of the HUD or the GUI, a character of
    // the font, or anything inside them; nothing else
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.FlatTextures.NUKAGE2").c_str(), "NUKAGE2");
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.WallTextures.WALL57_3.column[4]").c_str(),
                 "WALL57_3");
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.Sprites.TROOA2A8").c_str(), "TROOA2A8");
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.Sprites.TROOA2A8.column[3]").c_str(), "TROOA2A8");
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.FlatTextures").isEmpty());
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.HUD.STFST01.column[3]").c_str(), "STFST01");
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.GUI.WIMAP0").c_str(), "WIMAP0");
    EXPECT_STREQ(DoomViewerElementPath::textureLumpOf("wad.contents.FONT.STCFN065").c_str(), "STCFN065");
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.Sprites").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.HUD").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.PLAYPAL").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.Levels.E1M1").isEmpty());
}

TEST(DoomViewerElementPathTest, given_pathsOfWallTextures_when_parsed_then_theLumpTheTextureAndThePatch)
{
    // Arrange
    const char* const paths[] = { "wad.contents.Patches.TEXTURE2", "wad.contents.Patches.TEXTURE2.textures",
        "wad.contents.Patches.TEXTURE2.offsets", "wad.contents.Patches.TEXTURE2.textureCount",
        "wad.contents.Patches.TEXTURE2.offsets.offset[7]", "wad.contents.Patches.TEXTURE2.textures.texture[7]",
        "wad.contents.Patches.TEXTURE2.textures.texture[7].width",
        "wad.contents.Patches.TEXTURE2.textures.texture[7].patches",
        "wad.contents.Patches.TEXTURE2.textures.texture[7].patches.patch[3]",
        "wad.contents.Patches.TEXTURE2.textures.texture[7].patches.patch[3].patchIndex" };
    const int textures[] = { 0, 0, 0, 0, 7, 7, 7, 7, 7, 7 };
    const int patches[] = { -1, -1, -1, -1, -1, -1, -1, -1, 3, 3 };

    for ( int i = 0; i < 10; i++ ) {
        // Action
        DoomViewerTextureSelection* selection = DoomViewerElementPath::textureOf(paths[i]);

        // Assert
        ASSERT_NE(selection, nullptr);
        EXPECT_STREQ(selection->getLump().c_str(), "TEXTURE2");
        EXPECT_EQ(selection->getTexture(), textures[i]);
        EXPECT_EQ(selection->getPatch(), patches[i]);
        delete selection;
    }
    EXPECT_EQ(DoomViewerElementPath::textureOf("wad.contents.Patches.PNAMES.names.patchName[3]"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::textureOf("wad.contents.Patches"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::textureOf("wad.contents.WallTextures.WALL00_3"), nullptr);
    EXPECT_STREQ(DoomViewerElementPath::lumpOf(paths[5]).c_str(), "TEXTURE2");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.contents.Patches").isEmpty());
}

TEST(DoomViewerElementPathTest, given_pathsOfSounds_when_parsed_then_theLumpOfTheSound)
{
    // Action and assert: a digitized sound, one of the PC speaker or anything inside them; nothing else
    EXPECT_STREQ(DoomViewerElementPath::soundOf("wad.contents.Sounds.DSPISTOL").c_str(), "DSPISTOL");
    EXPECT_STREQ(DoomViewerElementPath::soundOf("wad.contents.Sounds.DSPISTOL[1]").c_str(), "DSPISTOL");
    EXPECT_STREQ(DoomViewerElementPath::soundOf("wad.contents.Sounds.DSPISTOL[1].samples").c_str(), "DSPISTOL");
    EXPECT_STREQ(DoomViewerElementPath::soundOf("wad.contents.Sounds.DPPISTOL").c_str(), "DPPISTOL");
    EXPECT_STREQ(DoomViewerElementPath::soundOf("wad.contents.Sounds.DSPISTOL.sound.samples").c_str(), "DSPISTOL");
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.Sounds.DSPISTOL.sound.sampleRate").c_str(),
                 "DSPISTOL");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.contents.Sounds").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::soundOf("wad.contents.Sounds").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::soundOf("wad.contents.DSPISTOL").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::soundOf("wad.contents.Sprites.TROOA2A8").isEmpty());
    EXPECT_TRUE(DoomViewerElementPath::textureLumpOf("wad.contents.Sounds.DSPISTOL").isEmpty());
}

TEST(DoomViewerElementPathTest, given_pathsOfInstruments_when_parsed_then_theInstrumentAndItsPart)
{
    // Arrange
    const char* const wholePaths[4] = {"wad.contents.GENMIDI", "wad.contents.GENMIDI.header",
                                       "wad.contents.GENMIDI.instruments", "wad.contents.GENMIDI.names"};
    const java::String instrument = "wad.contents.GENMIDI.instruments.instrument[130]";
    const java::String voice = instrument + ".voices.voice[1]";
    const java::String partPaths[6] = {instrument,
                                       voice,
                                       voice + ".modulator",
                                       voice + ".carrier.waveform",
                                       voice + ".feedback",
                                       voice + ".noteOffset"};

    // Assert
    for ( int i = 0; i < 4; i++ ) {
        DoomViewerInstrumentSelection* selection = DoomViewerElementPath::instrumentOf(wholePaths[i]);
        ASSERT_NE(selection, nullptr);
        EXPECT_EQ(selection->getInstrument(), -1);
        delete selection;
    }
    for ( int i = 0; i < 6; i++ ) {
        DoomViewerInstrumentSelection* selection = DoomViewerElementPath::instrumentOf(partPaths[i]);
        ASSERT_NE(selection, nullptr);
        EXPECT_STREQ(selection->getLump().c_str(), "GENMIDI");
        EXPECT_EQ(selection->getInstrument(), 130);
        EXPECT_STREQ(DoomViewerElementPath::pathOfInstrument("GENMIDI", 130, selection->getPart()).c_str(),
                     partPaths[i].c_str());
        delete selection;
    }
    DoomViewerInstrumentSelection* named =
        DoomViewerElementPath::instrumentOf("wad.contents.GENMIDI.names.instrumentName[7]");
    DoomViewerInstrumentSelection* flags = DoomViewerElementPath::instrumentOf(instrument + ".flags");
    ASSERT_NE(named, nullptr);
    ASSERT_NE(flags, nullptr);
    EXPECT_EQ(named->getInstrument(), 7);
    EXPECT_EQ(flags->getInstrument(), 130);
    EXPECT_EQ(DoomViewerElementPath::instrumentOf("wad.contents.MIDI.D_E1M1"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::instrumentOf("wad.contents.PLAYPAL"), nullptr);
    delete named;
    delete flags;
}

TEST(DoomViewerElementPathTest, given_pathsOfMusics_when_parsed_then_theLumpAndTheEvent)
{
    // Action
    DoomViewerMusicSelection* whole = DoomViewerElementPath::musicOf("wad.contents.MIDI.D_E1M1");
    DoomViewerMusicSelection* event =
        DoomViewerElementPath::musicOf("wad.contents.MIDI.D_E1M1[1].track.event[12].key");
    DoomViewerMusicSelection* header =
        DoomViewerElementPath::musicOf("wad.contents.MIDI.D_E1M1.header.instruments");

    // Assert
    ASSERT_NE(whole, nullptr);
    ASSERT_NE(event, nullptr);
    ASSERT_NE(header, nullptr);
    EXPECT_STREQ(whole->getLump().c_str(), "D_E1M1");
    EXPECT_EQ(whole->getEvent(), -1);
    EXPECT_STREQ(event->getLump().c_str(), "D_E1M1");
    EXPECT_EQ(event->getEvent(), 12);
    EXPECT_STREQ(DoomViewerElementPath::pathOfMusicEvent(event->getPath(), 12).c_str(),
                 "wad.contents.MIDI.D_E1M1[1].track.event[12]");
    EXPECT_EQ(header->getEvent(), -1);
    delete whole;
    delete event;
    delete header;
    EXPECT_STREQ(DoomViewerElementPath::lumpOf("wad.contents.MIDI.D_E1M1.track").c_str(), "D_E1M1");
    EXPECT_TRUE(DoomViewerElementPath::lumpOf("wad.contents.MIDI").isEmpty());
    EXPECT_EQ(DoomViewerElementPath::musicOf("wad.contents.MIDI"), nullptr);
    EXPECT_EQ(DoomViewerElementPath::musicOf("wad.contents.Sounds.DSPISTOL"), nullptr);
}
