#ifndef __DOOM_MAP_WALL_PICKER__
#define __DOOM_MAP_WALL_PICKER__

class Camera;
class DoomMap;
class DoomMapMedia;
class DoomSurface;
class Ray;
class Vector2Di;
class Vector3Dd;

/**
The walls of a map of the Doom engine, to find the one that is seen at a pixel of a view of its surfaces, such as the
one of the eyes of the player.

It answers the question of visibility as the engine does (R_RenderBSPNode), for one ray instead of the columns of the
screen: it walks the BSP from its root, at each node first the side where the ray comes from and then, when the ray
crosses the partition line, the other one, so that the leaves come from the nearest to the farthest. The first surface
that the ray meets is the one that is seen, and nothing behind it is looked at. The ray meets the floor and the ceiling
of a leaf, but those of the sky, which are not drawn, and the parts of the walls as DoomMapSurfaces makes them: it goes
through the openings and through the holes of the masked textures.

The same walk gives the sector of the surface that is seen (pickSector): the one of the floor or the ceiling, or the one
in front of the seg of the wall, which is the sector whose surfaces DoomMapSurfaces::ofSector gives with that wall. It
also gives the leaf of the BSP where that surface is (pickLeaf), whose surfaces DoomMapSurfaces::ofLeaves gives, and
the line segment of the wall (pickLineSegment), whose surfaces DoomMapSurfaces::ofLineSegment gives.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomMapWallPicker`.
C++ port note: the picks are const, as they were before the sectors, so the sector, the leaf and the line segment of the
last walk are mutable.
*/
class DoomMapWallPicker {
public:
    /// What pick gives when no wall is seen at the pixel
    static constexpr int NONE = -1;

private:
    /// What the walk gives to go on with the next leaf
    static constexpr int NOTHING_YET = -2;
    /// The length of the rays, in map units: longer than any map
    static constexpr double REACH = 1.0e6;
    /// How far from its leaf a seg may be, in map units: the vertices where the BSP cuts the lines are rounded
    static constexpr double ROUNDING = 1.0;

    const DoomMap& map;
    const DoomMapMedia& media;
    /// The sector of the surface that the last walk found, or NONE
    mutable int sector;
    /// The leaf where the last walk found its surface, or NONE
    mutable int leaf;
    /// The line segment of the wall that the last walk found, or NONE
    mutable int lineSegment;

    /**
    Looks for the first surface in a child of a node, for the part of the ray
    inside it
    @return the index of a side, NONE when the first surface is not a wall, or
    NOTHING_YET
    */
    int walk(int child, const Ray& ray, double from, double to) const;

    int walkLeaf(int leafIndex, const Ray& ray, double from, double to) const;

    /**
    Where the ray meets the floor or the ceiling of a leaf, or REACH * 2 when
    it does not
    */
    double flatAlong(int leafIndex, const Ray& ray, double from,
                     double to) const;

    /**
    Whether a seg has a part of a wall at a point of its plane
    */
    bool hasWallAt(int segIndex, const Vector3Dd& point) const;

    /**
    Whether a point of the plane of a wall, a rectangle that starts at its
    lower left corner, is inside it
    */
    static bool isInside(const DoomSurface& wall, const Vector3Dd& point);

    /**
    The cross product, in the plan, of a direction and the vector to the origin
    of the ray: negative at its right side
    */
    static double crossFrom(const Vector2Di& start, const Vector2Di& direction,
                            const Ray& ray);

    /**
    What that cross product grows for each map unit along the ray
    */
    static double crossAlong(const Vector2Di& direction, const Ray& ray);

    DoomMapWallPicker(const DoomMapWallPicker& other);
    DoomMapWallPicker& operator=(const DoomMapWallPicker& other);

public:
    /**
    The map and its media must outlive the picker.
    @param inMedia the images of the map, which give the holes of its masked
    textures
    */
    DoomMapWallPicker(const DoomMap& inMap, const DoomMapMedia& inMedia);

    /**
    The side of a line whose wall is seen at a pixel
    @param camera the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the side in DoomMap::getLineSides(), or NONE when a
    floor, a ceiling or the sky is seen
    */
    int pick(Camera* camera, double x, double y) const;

    /**
    The side of a line whose wall is the first surface that a ray meets, or
    NONE
    */
    int pickAlong(const Ray& ray) const;

    /**
    The sector of the surface that is seen at a pixel: the one of a floor or a
    ceiling, or the one in front of a wall
    @param camera the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the sector in DoomMap::getSectors(), or NONE when the
    sky or nothing is seen
    */
    int pickSector(Camera* camera, double x, double y) const;

    /**
    The sector of the first surface that a ray meets, or NONE
    */
    int pickSectorAlong(const Ray& ray) const;

    /**
    The leaf of the BSP where the surface that is seen at a pixel is: the one
    of a floor or a ceiling, or the one in front of a wall
    @param camera the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the leaf in DoomMap::getLeaves(), or NONE when the
    sky or nothing is seen
    */
    int pickLeaf(Camera* camera, double x, double y) const;

    /**
    The leaf of the first surface that a ray meets, or NONE
    */
    int pickLeafAlong(const Ray& ray) const;

    /**
    The line segment whose wall is seen at a pixel
    @param camera the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the line segment in DoomMap::getLineSegments(), or
    NONE when a floor, a ceiling or the sky is seen
    */
    int pickLineSegment(Camera* camera, double x, double y) const;

    /**
    The line segment of the wall that is the first surface that a ray meets,
    or NONE
    */
    int pickLineSegmentAlong(const Ray& ray) const;
};

#endif
