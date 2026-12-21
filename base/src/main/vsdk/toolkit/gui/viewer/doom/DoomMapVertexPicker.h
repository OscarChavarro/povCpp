#ifndef __DOOM_MAP_VERTEX_PICKER__
#define __DOOM_MAP_VERTEX_PICKER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPick.h"

class Camera;
class DoomSurface;

/**
The vertices of the 3D model of a map of the Doom engine, to find the one the user points to in a view of the map: the
ones that come from a vertex of its VERTEXES lump (DoomMapVertexColumn) and the ones that only the model has, which are
the corners of the polygons of the leaves of the BSP, cut by its partition lines, and the ends of the pieces of the
textures with holes.

pick has gravity: it gives the vertex whose pixel is the nearest to the pointer, up to GRAVITY pixels from it. A vertex
of the lump wins a tie, and a vertex of the model at less than SAME_PLACE map units of it in the plan is that vertex.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomMapVertexPicker`.
*/
class DoomMapVertexPicker {
public:
    /// The greatest distance from the pointer to the vertex it picks, in pixels
    static constexpr double GRAVITY = 24.0;
    /// The distance in the plan under which two vertices are the same, in map units
    static constexpr double SAME_PLACE = 0.5;

private:
    java::ArrayList<DoomMapVertexColumn> columns;
    java::ArrayList<DoomMapVertexPick> modelVertices;

    bool isOfTheMap(const Vector3Dd& position) const;
    static double squaredDistance(Camera* camera, const Vector3Dd& position,
                                  double x, double y);

public:
    /**
    @param inColumns the columns of all the vertices of the map, copied
    */
    explicit DoomMapVertexPicker(
        const java::ArrayList<DoomMapVertexColumn>& inColumns);

    /**
    Adds the vertices of a surface of the map that only the model has.
    */
    void addSurface(const DoomSurface& surface);

    /**
    @param camera the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @param outPick receives the nearest vertex to the pointer, if any
    @return false when no vertex is near (Java: null)
    */
    bool pick(Camera* camera, double x, double y,
              DoomMapVertexPick* outPick) const;
};

#endif
