#include <gtest/gtest.h>
#include <cmath>

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomBspLeafPolygons, with their helpers.
*/
class DoomBspLeafPolygonsTest : public ::testing::Test
{
  protected:
    /**
    Two square rooms side by side, split by the line x = 64, which is the
    partition of the only node and has one seg for each side
    */
    static DoomMap twoRooms();

    /**
    Positive for a polygon that goes counterclockwise
    */
    static double signedArea(const java::ArrayList<Vector2Dd> &polygon);

    static double perimeter(const java::ArrayList<Vector2Dd> &polygon);

    static Vector2Dd centroid(const java::ArrayList<Vector2Dd> &polygon);

    /**
    True when every vertex of the segs of the sub sector is on one line: the sub
    sector has no area
    */
    static bool isFlat(const DoomMap &map, int subSector);

    /**
    Whether the boundary of each sector is closed: every vertex starts as many of its edges as it ends (the sectors
    61 and 62 of E4M1 of The Ultimate Doom are open)
    */
    static java::ArrayList<bool> closedSectors(const DoomMap &map);

    /**
    The sector of a sub sector: the one of the side of its first seg
    */
    static int sectorOf(const DoomMap &map, int subSector);

    /**
    The area of the closed sectors of a map, from its lines: each side of a line is an
    edge of the boundary of its sector, with the sector on its right
    */
    static double sectorsArea(const DoomMap &map, const java::ArrayList<bool> &closed);

    /**
    Checks the polygons of a map: only the sub sectors without area have no
    polygon, every polygon goes counterclockwise, the center of each one that is
    not too thin to hold it is in its own sub sector, and together the ones of
    the closed sectors cover those sectors, but for one percent
    */
    static void checkPolygons(const DoomMap &map);

    /**
    The polygons of every map of a WAD file of the tests are in their sub sectors, and the WAD has the maps given
    */
    static void expectEachPolygonInItsSubSector(const char *fileName, int mapCount);
};

DoomMap DoomBspLeafPolygonsTest::twoRooms()
{
    java::ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(64, 0));
    vertices.add(Vector2Di(128, 0));
    vertices.add(Vector2Di(128, 128));
    vertices.add(Vector2Di(64, 128));
    vertices.add(Vector2Di(0, 128));
    java::ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 128, java::String("FLOOR4_8"), java::String("CEIL3_5"), 160, 0, 0));
    sectors.add(DoomSector(0, 128, java::String("FLOOR4_8"), java::String("CEIL3_5"), 160, 0, 0));
    java::ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("-"), java::String("-"), 1));
    sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("-"), java::String("-"), 0));
    java::ArrayList<DoomLine> lines;
    lines.add(DoomLine(1, 4, 4, 0, 0, 0, 1));
    java::ArrayList<DoomBspLineSegment> segs;
    segs.add(DoomBspLineSegment(1, 4, 0x4000, 0, 0, 0));
    segs.add(DoomBspLineSegment(4, 1, -0x4000, 0, 1, 0));
    java::ArrayList<DoomBspLeaf> subSectors;
    subSectors.add(DoomBspLeaf(1, 0));
    subSectors.add(DoomBspLeaf(1, 1));
    java::ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(64, 0), Vector2Di(0, 128), Bounds2Di(Vector2Di(64, 0), Vector2Di(128, 128)),
                          Bounds2Di(Vector2Di(0, 0), Vector2Di(64, 128)), 0 | DoomBspNode::LEAF_FLAG,
                          1 | DoomBspNode::LEAF_FLAG));
    java::ArrayList<short> blockWords;
    java::ArrayList<unsigned char> rejectBytes;
    return DoomMap(java::String("TEST"), DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, DoomLineBlockGrid(blockWords),
                   DoomSectorReachRejectionTable(2, rejectBytes));
}

double DoomBspLeafPolygonsTest::signedArea(const java::ArrayList<Vector2Dd> &polygon)
{
    double area = 0.0;
    for (int i = 0; i < polygon.size(); i++)
    {
        const Vector2Dd &a = polygon.get(i);
        const Vector2Dd &b = polygon.get((i + 1) % static_cast<int>(polygon.size()));
        area += a.x * b.y - b.x * a.y;
    }
    return area / 2.0;
}

double DoomBspLeafPolygonsTest::perimeter(const java::ArrayList<Vector2Dd> &polygon)
{
    double length = 0.0;
    for (int i = 0; i < polygon.size(); i++)
    {
        const Vector2Dd &a = polygon.get(i);
        const Vector2Dd &b = polygon.get((i + 1) % static_cast<int>(polygon.size()));
        length += std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
    }
    return length;
}

Vector2Dd DoomBspLeafPolygonsTest::centroid(const java::ArrayList<Vector2Dd> &polygon)
{
    Vector2Dd sum;
    for (int i = 0; i < polygon.size(); i++)
    {
        sum = sum.add(polygon.get(i));
    }
    return sum.multiply(1.0 / static_cast<double>(polygon.size()));
}

bool DoomBspLeafPolygonsTest::isFlat(const DoomMap &map, int subSector)
{
    const DoomBspLeaf &leaf = map.getLeaves().get(subSector);
    const DoomBspLineSegment &first = map.getLineSegments().get(leaf.getFirstLineSegment());
    const Vector2Di &origin = map.getVertices().get(first.getStartVertex());
    const Vector2Di direction = map.getVertices().get(first.getEndVertex()).subtract(origin);
    for (int i = 0; i < leaf.getLineSegmentCount(); i++)
    {
        const DoomBspLineSegment &seg = map.getLineSegments().get(leaf.getFirstLineSegment() + i);
        const int ends[] = { seg.getStartVertex(), seg.getEndVertex() };
        for (int j = 0; j < 2; j++)
        {
            const Vector2Di relative = map.getVertices().get(ends[j]).subtract(origin);
            if (static_cast<long long>(direction.x()) * relative.y() !=
                static_cast<long long>(direction.y()) * relative.x())
            {
                return false;
            }
        }
    }
    return true;
}

java::ArrayList<bool> DoomBspLeafPolygonsTest::closedSectors(const DoomMap &map)
{
    const int vertices = static_cast<int>(map.getVertices().size());
    const int sectors = static_cast<int>(map.getSectors().size());
    java::ArrayList<int> balance;
    for (int i = 0; i < vertices * sectors; i++)
    {
        balance.add(0);
    }
    for (int i = 0; i < map.getLines().size(); i++)
    {
        const DoomLine &line = map.getLines().get(i);
        if (line.hasFrontSide())
        {
            const int sector = map.getLineSides().get(line.getFrontSide()).getSector();
            balance.get(sector * vertices + line.getStartVertex())++;
            balance.get(sector * vertices + line.getEndVertex())--;
        }
        if (line.hasBackSide())
        {
            const int sector = map.getLineSides().get(line.getBackSide()).getSector();
            balance.get(sector * vertices + line.getEndVertex())++;
            balance.get(sector * vertices + line.getStartVertex())--;
        }
    }
    java::ArrayList<bool> closed;
    for (int sector = 0; sector < sectors; sector++)
    {
        bool balanced = true;
        for (int vertex = 0; vertex < vertices && balanced; vertex++)
        {
            balanced = balance.get(sector * vertices + vertex) == 0;
        }
        closed.add(balanced);
    }
    return closed;
}

int DoomBspLeafPolygonsTest::sectorOf(const DoomMap &map, int subSector)
{
    const DoomBspLineSegment &seg = map.getLineSegments().get(map.getLeaves().get(subSector).getFirstLineSegment());
    const DoomLine &line = map.getLines().get(seg.getLine());
    return map.getLineSides().get(seg.getSide() == 0 ? line.getFrontSide() : line.getBackSide()).getSector();
}

double DoomBspLeafPolygonsTest::sectorsArea(const DoomMap &map, const java::ArrayList<bool> &closed)
{
    double area = 0.0;
    for (int i = 0; i < map.getLines().size(); i++)
    {
        const DoomLine &line = map.getLines().get(i);
        const Vector2Di &a = map.getVertices().get(line.getStartVertex());
        const Vector2Di &b = map.getVertices().get(line.getEndVertex());
        const double cross = static_cast<double>(a.x()) * b.y() - static_cast<double>(b.x()) * a.y();
        if (line.hasFrontSide() &&
            closed.get(map.getLineSides().get(line.getFrontSide()).getSector()))
        {
            area -= cross / 2.0;
        }
        if (line.hasBackSide() &&
            closed.get(map.getLineSides().get(line.getBackSide()).getSector()))
        {
            area += cross / 2.0;
        }
    }
    return area;
}

void DoomBspLeafPolygonsTest::checkPolygons(const DoomMap &map)
{
    const DoomBspLeafPolygons polygons(map);
    ASSERT_EQ(map.getLeaves().size(), polygons.getPolygonCount());
    const java::ArrayList<bool> closed = closedSectors(map);
    int empty = 0;
    int outside = 0;
    double area = 0.0;
    for (int i = 0; i < polygons.getPolygonCount(); i++)
    {
        const java::ArrayList<Vector2Dd> &polygon = polygons.getPolygon(i);
        area += polygon.size() == 0 || !closed.get(sectorOf(map, i)) ? 0.0 : signedArea(polygon);
        if (polygon.size() == 0)
        {
            empty += isFlat(map, i) ? 0 : 1;
            continue;
        }
        EXPECT_GT(signedArea(polygon), 0.0) << map.getName().c_str() << ", sub sector " << i;
        const Vector2Dd center = centroid(polygon);
        const Vector2Di point(static_cast<int>(std::floor(center.x + 0.5)),
                              static_cast<int>(std::floor(center.y + 0.5)));
        // The centroid rounded to integers is inside the polygons that are not slivers (about four units wide
        // at least: the node builders of some WADs leave slivers of one unit, and thin triangles)
        if (signedArea(polygon) > 64.0 && signedArea(polygon) > 2.0 * perimeter(polygon) && map.leafAt(point) != i)
        {
            outside++;
        }
    }
    EXPECT_EQ(0, empty) << map.getName().c_str();
    EXPECT_EQ(0, outside) << map.getName().c_str();
    // The vertices that the node builder added to split segs are rounded to
    // integers, and some sectors are not closed
    const double expected = sectorsArea(map, closed);
    EXPECT_NEAR(expected, area, 0.01 * expected) << map.getName().c_str();
}

TEST_F(DoomBspLeafPolygonsTest, CutsTheBoundsWithThePartitionsAndTheSegs)
{
    // Action
    const DoomBspLeafPolygons polygons(twoRooms());

    // Assert
    ASSERT_EQ(2, polygons.getPolygonCount());
    EXPECT_DOUBLE_EQ(64.0 * 128.0, signedArea(polygons.getPolygon(0)));
    EXPECT_DOUBLE_EQ(64.0 * 128.0, signedArea(polygons.getPolygon(1)));
    EXPECT_DOUBLE_EQ(96.0, centroid(polygons.getPolygon(0)).x);
    EXPECT_DOUBLE_EQ(32.0, centroid(polygons.getPolygon(1)).x);
}

void DoomBspLeafPolygonsTest::expectEachPolygonInItsSubSector(const char *fileName, int mapCount)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound(fileName).c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const java::ArrayList<int> maps = DoomMapPersistence::findMaps(directory);

    // Action and assert
    for (int i = 0; i < maps.size(); i++)
    {
        checkPolygons(DoomMapPersistence::importMap(*in, directory, maps.get(i), DoomSkyBackground("F_SKY1", "SKY1")));
    }
    in->close();
    delete in;
    EXPECT_EQ(mapCount, maps.size());
}
TEST_F(DoomBspLeafPolygonsTest, EachPolygonOfTheMapsOfTheDoomWadIsInItsSubSector)
{
    expectEachPolygonInItsSubSector("doom.wad", 36);
}

TEST_F(DoomBspLeafPolygonsTest, EachPolygonOfTheMapsOfTheSharewareWadIsInItsSubSector)
{
    expectEachPolygonInItsSubSector("doomShareware.wad", 36);
}
