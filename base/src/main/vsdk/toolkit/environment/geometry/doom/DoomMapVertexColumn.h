#ifndef __DOOM_MAP_VERTEX_COLUMN__
#define __DOOM_MAP_VERTEX_COLUMN__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

class DoomMap;

/**
The vertices of the 3D model of a map of the Doom engine that come from one vertex of its VERTEXES lump. The map is
2.5D: a vertex is only a point (x, y) of the plan, and the walls that meet at it give it one 3D vertex for each
different height of a floor or a ceiling of the sectors around it, all with the same x and y. The column keeps those
heights, from the lowest to the highest one.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomMapVertexColumn`.
C++ port note: the default one, which the lists need, is a vertex 0 at the origin with the height 0.
*/
class DoomMapVertexColumn {
  private:
    int index;
    Vector2Di position;
    java::ArrayList<int> heights;

    static void addHeights(const DoomMap &map, int sector, java::ArrayList<int> &heights);

  public:
    DoomMapVertexColumn();

    /**
    @param inIndex the index of the vertex in DoomMap::getVertices()
    @param inPosition where the vertex is in the plan, in map units
    @param inHeights the heights of its 3D vertices, at least one, in any order and maybe repeated
    */
    DoomMapVertexColumn(int inIndex, const Vector2Di &inPosition, const java::ArrayList<int> &inHeights);

    /**
    The columns of all the vertices of a map, in their order. A vertex that no line segment uses takes the floor and
    the ceiling of the sector where it is.
    */
    static java::ArrayList<DoomMapVertexColumn> columnsOf(const DoomMap &map);

    int getIndex() const;
    const Vector2Di &getPosition() const;

    /**
    The number of 3D vertices of the column
    */
    int getHeightCount() const;
    int getHeight(int i) const;
    int getLowest() const;
    int getHighest() const;
};

#endif
