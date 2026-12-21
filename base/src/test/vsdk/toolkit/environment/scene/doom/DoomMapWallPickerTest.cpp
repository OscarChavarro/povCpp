#include <cmath>
#include <gtest/gtest.h>
#include <vector>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfacesTestRooms.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapWallPicker.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"

/**
The tests of DoomMapWallPicker, with the rooms of DoomMapSurfacesTest, and against all the surfaces of E1M1.
*/
class DoomMapWallPickerTest : public ::testing::Test, protected DoomMapSurfacesTestRooms
{
  protected:
    static int pick(const char *middle, const Vector3Dd &origin, const Vector3Dd &direction);

    static int pickSector(const Vector3Dd &origin, const Vector3Dd &direction);

    /**
    The distance along a ray to a surface, or infinity; its polygon is convex
    */
    static double distanceTo(const DoomSurface &surface, const Ray &ray);

    /**
    The distance in the plan from a point to the line of a side
    */
    static double distanceToSide(const DoomMap &map, int lineSide, const Vector3Dd &point);
};

int DoomMapWallPickerTest::pick(const char *middle, const Vector3Dd &origin, const Vector3Dd &direction)
{
    const DoomMap map = rooms(0, middle, 0, false);
    DoomMapMedia *images = media();
    const int picked = DoomMapWallPicker(map, *images).pickAlong(Ray(origin, direction));
    delete images;
    return picked;
}

int DoomMapWallPickerTest::pickSector(const Vector3Dd &origin, const Vector3Dd &direction)
{
    const DoomMap map = rooms(0, "-", 0, false);
    DoomMapMedia *images = media();
    const int picked = DoomMapWallPicker(map, *images).pickSectorAlong(Ray(origin, direction));
    delete images;
    return picked;
}

double DoomMapWallPickerTest::distanceTo(const DoomSurface &surface, const Ray &ray)
{
    const java::ArrayList<Vector3Dd> &corners = surface.getVertices();
    const Vector3Dd first = corners.get(0);
    const Vector3Dd normal = corners.get(1).subtract(first).crossProduct(corners.get(2).subtract(first));
    const double facing = normal.dotProduct(ray.getDirection());
    const double distance = facing == 0.0 ? -1.0 : normal.dotProduct(first.subtract(ray.getOrigin())) / facing;
    if (!(distance >= 0.0))
    {
        return java::Double::POSITIVE_INFINITY;
    }
    const Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(distance));
    for (int i = 0; i < corners.size(); i++)
    {
        const Vector3Dd along = corners.get((i + 1) % corners.size()).subtract(corners.get(i));
        if (along.crossProduct(point.subtract(corners.get(i))).dotProduct(normal) < 0.0)
        {
            return java::Double::POSITIVE_INFINITY;
        }
    }
    return distance;
}

double DoomMapWallPickerTest::distanceToSide(const DoomMap &map, int lineSide, const Vector3Dd &point)
{
    double nearest = java::Double::POSITIVE_INFINITY;
    for (int i = 0; i < map.getLines().size(); i++)
    {
        const DoomLine &line = map.getLines().get(i);
        if (line.getSide(0) != lineSide && line.getSide(1) != lineSide)
        {
            continue;
        }
        const Vector2Di &start = map.getVertices().get(line.getStartVertex());
        const Vector2Di along = map.getVertices().get(line.getEndVertex()).subtract(start);
        const double cross = along.x() * (point.y() - start.y()) - along.y() * (point.x() - start.x());
        nearest = java::Math::min(nearest, java::Math::abs(cross) / std::hypot(along.x(), along.y()));
    }
    return nearest;
}

TEST_F(DoomMapWallPickerTest, ARayMeetsThePartsOfTheWallAndGoesThroughItsOpening)
{
    // Arrange: the wall is at x = 64, with its opening from 16 to 96
    const Vector3Dd west(-1, 0, 0);
    const int none = DoomMapWallPicker::NONE;

    // Action and assert
    EXPECT_EQ(0, pick("-", Vector3Dd(120, 64, 8), west));
    EXPECT_EQ(0, pick("-", Vector3Dd(120, 64, 110), west));
    EXPECT_EQ(none, pick("-", Vector3Dd(120, 64, 50), west));
}

TEST_F(DoomMapWallPickerTest, AFloorHidesTheWallBehindIt)
{
    // Action and assert: the first ray meets the floor at x = 110, the second one the wall at the height 2
    const int none = DoomMapWallPicker::NONE;
    EXPECT_EQ(none, pick("-", Vector3Dd(120, 64, 10), Vector3Dd(-1, 0, -1)));
    EXPECT_EQ(0, pick("-", Vector3Dd(120, 64, 58), Vector3Dd(-1, 0, -1)));
}

TEST_F(DoomMapWallPickerTest, ARayGoesThroughTheHolesOfAMaskedTexture)
{
    // Arrange: the texture hangs from 96, its column 1 has only holes, and the wall starts at its column 8
    const Vector3Dd west(-1, 0, 0);
    const int none = DoomMapWallPicker::NONE;

    // Action and assert
    EXPECT_EQ(0, pick("MASK", Vector3Dd(120, 64.5, 95.5), west));
    EXPECT_EQ(none, pick("MASK", Vector3Dd(120, 65.5, 95.5), west));
}

TEST_F(DoomMapWallPickerTest, TheSectorOfTheSurfaceSeenIsPicked)
{
    // Action and assert: the lower part of the wall faces the right room (sector 0), the floor of the right room,
    // the ceiling of the left room (sector 1), and nothing through the opening of a map without outer walls
    EXPECT_EQ(0, pickSector(Vector3Dd(120, 64, 8), Vector3Dd(-1, 0, 0)));
    EXPECT_EQ(0, pickSector(Vector3Dd(120, 64, 10), Vector3Dd(-1, 0, -1)));
    EXPECT_EQ(1, pickSector(Vector3Dd(10, 64, 50), Vector3Dd(1, 0, 1)));
    EXPECT_EQ(DoomMapWallPicker::NONE, pickSector(Vector3Dd(120, 64, 50), Vector3Dd(-1, 0, 0)));
}

TEST_F(DoomMapWallPickerTest, TheLineSegmentOfTheWallSeenIsPicked)
{
    // Arrange
    const DoomMap map = rooms(0, "-", 0, false);
    DoomMapMedia *images = media();
    const DoomMapWallPicker picker(map, *images);

    // Action and assert: the lower part of the wall is on the seg 0, which runs along the front side; a floor and
    // the opening have no seg
    EXPECT_EQ(0, picker.pickLineSegmentAlong(Ray(Vector3Dd(120, 64, 8), Vector3Dd(-1, 0, 0))));
    EXPECT_EQ(DoomMapWallPicker::NONE,
              picker.pickLineSegmentAlong(Ray(Vector3Dd(120, 64, 10), Vector3Dd(-1, 0, -1))));
    EXPECT_EQ(DoomMapWallPicker::NONE,
              picker.pickLineSegmentAlong(Ray(Vector3Dd(120, 64, 50), Vector3Dd(-1, 0, 0))));
    delete images;
}

TEST_F(DoomMapWallPickerTest, ThePickedWallIsTheNearestSurfaceOfE1M1)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const int index = directory.findLump("E1M1");
    const DoomMap map = DoomMapPersistence::importMap(*in, directory, index, DoomSkyBackground("F_SKY1", "SKY1"));
    const java::ArrayList<DoomMapThing> things = DoomMapPersistence::importMapThings(*in, directory, index);
    DoomMapMedia *images = DoomMapMediaPersistence::importMedia(*in, directory, map);
    in->close();
    delete in;
    const DoomMapSurfaces surfaces(map, *images);
    const DoomMapWallPicker picker(map, *images);
    int rays = 0;
    int walls = 0;
    int wrong = 0;

    // Action: rays from the eyes of a player at some things, in all directions
    for (int t = 0; t < things.size(); t += 8)
    {
        const Vector2Di place = things.get(t).getPosition();
        const DoomSector &sector = map.getSectors().get(map.getLeafSector(map.leafAt(place)));
        const Vector3Dd eyes(place.x(), place.y(), sector.getFloorHeight() + 41);
        for (int i = 0; i < 100; i++)
        {
            const double yaw = 0.0137 + i * 2.39996;
            const double pitch = -0.6 + 0.0121 * i;
            const Ray ray(eyes, Vector3Dd(std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch),
                                          std::sin(pitch)));
            double nearest = java::Double::POSITIVE_INFINITY;
            bool isWall = false;
            for (int s = 0; s < surfaces.getSurfaceCount(); s++)
            {
                const double distance = distanceTo(surfaces.getSurface(s), ray);
                if (distance < nearest)
                {
                    nearest = distance;
                    isWall = !surfaces.getSurface(s).isFlat();
                }
            }
            const int picked = picker.pickAlong(ray);
            rays++;
            walls += isWall ? 1 : 0;
            // The vertices of the segs are rounded, so that the walls drawn are up to a map unit from their line
            if (isWall != (picked >= 0) ||
                (isWall && distanceToSide(map, picked, eyes.add(ray.getDirection().multiply(nearest))) > 1.0))
            {
                wrong++;
            }
        }
    }
    delete images;

    // Assert
    EXPECT_GT(walls, 500);
    EXPECT_GT(rays - walls, 500);
    EXPECT_EQ(0, wrong) << "of " << rays;
}

TEST_F(DoomMapWallPickerTest, ThePickedSectorIsTheOneOfTheNearestSurfaceOfE1M1)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const int index = directory.findLump("E1M1");
    const DoomMap map = DoomMapPersistence::importMap(*in, directory, index, DoomSkyBackground("F_SKY1", "SKY1"));
    const java::ArrayList<DoomMapThing> things = DoomMapPersistence::importMapThings(*in, directory, index);
    DoomMapMedia *images = DoomMapMediaPersistence::importMedia(*in, directory, map);
    in->close();
    delete in;
    // C++ port note: a vector, as DoomMapSurfaces has no public default constructor for java::ArrayList
    std::vector<DoomMapSurfaces> sectors;
    for (int s = 0; s < map.getSectors().size(); s++)
    {
        sectors.push_back(DoomMapSurfaces::ofSector(map, *images, s));
    }
    const DoomMapWallPicker picker(map, *images);
    int rays = 0;
    int wrong = 0;

    // Action: rays from the eyes of a player at some things, in all directions
    for (int t = 0; t < things.size(); t += 8)
    {
        const Vector2Di place = things.get(t).getPosition();
        const DoomSector &sector = map.getSectors().get(map.getLeafSector(map.leafAt(place)));
        const Vector3Dd eyes(place.x(), place.y(), sector.getFloorHeight() + 41);
        for (int i = 0; i < 100; i++)
        {
            const double yaw = 0.0137 + i * 2.39996;
            const double pitch = -0.6 + 0.0121 * i;
            const Ray ray(eyes, Vector3Dd(std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch),
                                          std::sin(pitch)));
            // The nearest surface of each sector, the nearest sector, and the nearest one of the others
            double nearest = java::Double::POSITIVE_INFINITY;
            double second = java::Double::POSITIVE_INFINITY;
            int expected = DoomMapWallPicker::NONE;
            for (int s = 0; s < static_cast<int>(sectors.size()); s++)
            {
                double ofSector = java::Double::POSITIVE_INFINITY;
                for (int k = 0; k < sectors[s].getSurfaceCount(); k++)
                {
                    ofSector = java::Math::min(ofSector, distanceTo(sectors[s].getSurface(k), ray));
                }
                if (ofSector < nearest)
                {
                    second = nearest;
                    nearest = ofSector;
                    expected = s;
                }
                else
                {
                    second = java::Math::min(second, ofSector);
                }
            }
            rays++;
            // Where two sectors meet, both are as near: the rounding of the segs may give either one
            if (second - nearest > 1.0 && picker.pickSectorAlong(ray) != expected)
            {
                wrong++;
            }
        }
    }
    delete images;

    // Assert
    EXPECT_GT(rays, 1000);
    EXPECT_EQ(0, wrong) << "of " << rays;
}
