#ifndef __DOOM_BSP_LEAF_POLYGONS__
#define __DOOM_BSP_LEAF_POLYGONS__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

/**
The floor of each leaf of a map, as a convex polygon in map units: the
region the BSP gives to the leaf (the bounds of the vertices of the map,
cut on the way from the root by the partition line of each node), cut by the
line of each of its line segments, whose right side faces the leaf.
The vertices go counterclockwise seen from above. A leaf that the cuts
leave without area has an empty polygon.

The WAD does not store these polygons: the engine draws floors and ceilings
column by column, and a polygon is what a mesh needs.
*/
class DoomBspLeafPolygons
{
  private:
    java::ArrayList<java::ArrayList<Vector2Dd>> polygons;

    void cutNode(const DoomMap &map, int child, const java::ArrayList<Vector2Dd> &region);
    void cutLeaf(const DoomMap &map, int leafIndex, const java::ArrayList<Vector2Dd> &region);
    static java::ArrayList<Vector2Dd> cut(const java::ArrayList<Vector2Dd> &polygon, const Vector2Dd &origin,
                                          const Vector2Dd &direction);
    static java::ArrayList<Vector2Dd> boxPolygon(const Bounds2Di &box);

  public:
    // Distance, in map units, under which a point is on a line
    static const double ON_LINE;

    explicit DoomBspLeafPolygons(const DoomMap &map);

    int getPolygonCount() const;
    const java::ArrayList<Vector2Dd> &getPolygon(int leaf) const;
};

inline int DoomBspLeafPolygons::getPolygonCount() const
{
    return static_cast<int>(polygons.size());
}

/**
The polygon of a leaf: an index in DoomMap::getLeaves()
*/
inline const java::ArrayList<Vector2Dd> &DoomBspLeafPolygons::getPolygon(int leaf) const
{
    return polygons.get(leaf);
}

#endif
