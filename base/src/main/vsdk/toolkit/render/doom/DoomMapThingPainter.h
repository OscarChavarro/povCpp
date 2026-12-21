#ifndef __DOOM_MAP_THING_PAINTER__
#define __DOOM_MAP_THING_PAINTER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/doom/DoomMapThingShape.h"

class PolyhedralBoundedSolid;

/**
Presents the things of a map of the Doom engine (DoomMapThing) as blocks in the scene of the map: each category
(DoomMapThingCategory) has a shape (DoomMapThingShape) and a color. The starts of the players are yellow arrows, the
starts of the deathmatch orange arrows and the monsters red arrows, all pointing where the thing faces; the
destinations of the teleports are cyan stars of six points, the health green crosses and the power ups magenta
ones, the armors blue diamonds and the keys white ones, the weapons gray squares and the ammunition brown ones, the
obstacles gray octagons and the decorations dark ones, and the points of the game and the unknown things triangles.

Each block is a polygon made with the Euler operators of VITRAL (`mvfs`, `smev`, `smef`, [MANT1988] 12.2) and
extruded with a translational sweep of its face ([MANT1988] 12.3.1). It points to +X from the origin, at its middle,
its base is on the plane z = 0 and it is `size` long; drawn, it is turned to the angle of the thing and moved to its
place (getModelMatrix), a little over the floor so that it does not cut it. The block of each shape is made once.

The backends that draw the blocks are the `DoomMapThingRenderer`s of each adapter (`OpenGL4DoomMapThingRenderer`,
`OpenGL1DoomMapThingRenderer`...), with the polyhedral bounded solid renderer of the adapter.

C++ port of Java's `vsdk.toolkit.render.doom.DoomMapThingPainter`.
C++ port note: the painter owns its blocks and deletes them, so it is not
copied; `createSolid` gives a new block owned by the caller.
*/
class DoomMapThingPainter {
public:
    /// The height of the base of a block over the floor, so that it does not cut it
    static constexpr double LIFT = 2.0;
    /// The light is this far west of a block, twice as far south and four times as far up, in map units
    static constexpr double LIGHT_DISTANCE = 100.0;

private:
    double size;
    PolyhedralBoundedSolid* solids[DoomMapThingShapeUtil::COUNT];
    RendererConfiguration quality;

    DoomMapThingPainter(const DoomMapThingPainter& other);
    DoomMapThingPainter& operator=(const DoomMapThingPainter& other);

    static RendererConfiguration createQuality();

    /**
    Adds the corners of a polygon centered at the origin, counterclockwise from the angle `first` (radians from +X),
    alternating the radius `outer` and the radius `inner`
    */
    static void addPolygon(java::ArrayList<Vector3Dd>& outline, int corners, double outer, double inner,
                           double first);

public:
    /**
    @param inSize the length of the blocks, from the tail to the tip of an arrow, in map units
    */
    explicit DoomMapThingPainter(double inSize);
    ~DoomMapThingPainter();

    double getSize() const;

    /**
    The height of the blocks: a sixth of their length
    */
    double getThickness() const;

    /**
    The block of a shape, made the first time it is asked for, owned by the painter
    */
    PolyhedralBoundedSolid* getSolid(DoomMapThingShape shape);

    /**
    The block of the things of a category, owned by the painter
    */
    PolyhedralBoundedSolid* getSolid(DoomMapThingCategory category);

    /**
    Flat faces, each with one color, so that the top and the sides of a block look different
    */
    const RendererConfiguration& getQuality() const;

    static DoomMapThingShape getShape(DoomMapThingCategory category);

    static ColorRgb getColor(DoomMapThingCategory category);

    /**
    The color of a category: dark where the light does not reach, bright where it does
    */
    static SimpleMaterial getMaterial(DoomMapThingCategory category);

    /**
    The outline of a shape, counterclockwise seen from +Z, centered at the origin and pointing to +X, `size` long
    */
    static java::ArrayList<Vector3Dd> createOutline(DoomMapThingShape shape, double size);

    /**
    The block of an outline, counterclockwise seen from +Z, `thickness` units high
    @return a new block, owned by the caller
    */
    static PolyhedralBoundedSolid* createSolid(const java::ArrayList<Vector3Dd>& outline, double thickness);

    /**
    The model matrix of a block: turned to an angle (radians counterclockwise from +X) and moved to a place, LIFT
    units over it
    */
    static Matrix4x4d getModelMatrix(double x, double y, double z, double angle);

    /**
    Where the light of a block at a place is: over it and to the south west of it, where the free camera looks
    from, so that it lights the top and the sides that face the camera, and the others are darker
    */
    static Vector3Dd getLightPosition(double x, double y, double z);
};

#endif
