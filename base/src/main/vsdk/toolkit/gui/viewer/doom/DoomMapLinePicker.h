#ifndef __DOOM_MAP_LINE_PICKER__
#define __DOOM_MAP_LINE_PICKER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineFrame.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePick.h"

class Camera;
class CameraRaySampler;
class DoomSurface;
class Ray;

/**
The horizontal lines of the 3D model of a map of the Doom engine, to find the one the user points to in a view of the
map: the ones that come from a line of its LINEDEFS lump (DoomMapLineFrame) at each of its heights, and the ones that
only the model has, which are the edges of the polygons of the leaves of the BSP that its partition lines make, and the
edges between the triangles those polygons are drawn with.

pick casts the ray of the pointer against a cylinder around each line, with round ends and a radius of GRAVITY pixels:
the ray meets the cylinder when its least distance to the line is less than the radius. Of all the lines it meets it
gives the one whose axis is the nearest to the ray, in pixels, and not the first one along the ray, so that a line is
picked as it is seen and lines that are near each other do not hide one another. A line of the lump wins an edge of the
model unless that edge is nearer by more than PREFERENCE pixels. The side of the line where the pointer is tells which of
its two oriented edges the user points to; pickSide is for a view of those edges, where the user points beside the line,
so there a line of the lump wins every edge of the model.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomMapLinePicker`.
*/
class DoomMapLinePicker {
public:
    /// The radius of the cylinder around each line, in pixels
    static constexpr double GRAVITY = 12.0;
    /// How much nearer an edge of the model has to be to be picked instead of a line of the map, in pixels
    static constexpr double PREFERENCE = 6.0;
    /// The distance in the plan under which a point is on a line, in map units
    static constexpr double SAME_PLACE = 0.5;

private:
    java::ArrayList<DoomMapLineFrame> frames;
    java::ArrayList<Vector3Dd> edgeStarts;
    java::ArrayList<Vector3Dd> edgeEnds;
    java::ArrayList<int> edgeKinds;

    void addEdge(int kind, const Vector3Dd& start, const Vector3Dd& end);
    static bool isOnLine(const DoomMapLineFrame& frame, const Vector3Dd& point);
    bool pickWith(Camera* camera, double x, double y, double preference,
                  DoomMapLinePick* outPick) const;

    /**
    The side of a line where a ray goes through the horizontal plane of a point
    of it: 0 at its right, 1 at its left
    */
    static int sideOf(const DoomMapLineFrame& frame, const Vector3Dd& position,
                      const Ray& ray);
    static Vector3Dd pointOf(const DoomMapVertexColumn& column, int height);

    /**
    The point of a segment that is the nearest to the infinite line of a ray
    */
    static Vector3Dd nearestPointOfSegment(const Ray& ray,
                                           const Vector3Dd& start,
                                           const Vector3Dd& end);

    /**
    The distance from a point to the ray, in the pixels of the view at the
    depth of the point; a point that is not in front of the camera is far from
    every ray
    */
    static double distanceInPixels(const CameraRaySampler& sampler,
                                   const Ray& ray, const Vector3Dd& point);

public:
    /**
    @param inFrames the frames of all the lines of the map, copied
    */
    explicit DoomMapLinePicker(
        const java::ArrayList<DoomMapLineFrame>& inFrames);

    /**
    Adds the edges of a floor or a ceiling of the map that only the model has:
    the sides of its polygon that are not on a line of the map, and the
    diagonals of the triangle fan of its first vertex. The edges of a wall are
    on its line.
    */
    void addSurface(const DoomSurface& surface);

    /**
    @param camera the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @param outPick receives the nearest line to the pointer, if any
    @return false when no line is near (Java: null)
    */
    bool pick(Camera* camera, double x, double y,
              DoomMapLinePick* outPick) const;

    /**
    As pick, but an edge of the model is picked only where no line of the map
    is near
    */
    bool pickSide(Camera* camera, double x, double y,
                  DoomMapLinePick* outPick) const;
};

#endif
