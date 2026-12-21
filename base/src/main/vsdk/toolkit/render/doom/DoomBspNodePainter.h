#ifndef __DOOM_BSP_NODE_PAINTER__
#define __DOOM_BSP_NODE_PAINTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class Bounds2Di;
class Camera;
class CameraRaySampler;
class ColorRgb;
class DoomBspNode;
class DoomBspPartitionLine;
class Gizmo2DDrawList;
class Gizmo3DDrawList;

/**
Presents a node of the BSP of a map of the Doom engine (DoomBspNode) as a
figure of the XY plane at a height of the map:

- a frame around each of the boxes of its children (`rightBounds` and
  `leftBounds`), with its side and its child inside its upper left corner
  (`right: 258`, `left: s59`, named as getChildName names them),
  of the color of the box of that child in the drawing of the tree
  (DoomBspTreeLayout::getChildColor), or yellow without it;
- its partition line in cyan, clipped to a window (DoomBspPartitionLine);
- a magenta arrow from `partitionOrigin` to `partitionOrigin +
  partitionDirection`, with a flat triangular head;
- a magenta square at `partitionOrigin`, with the number of the node beside it
  in white, followed by `(root)` for the root of the tree.

Every part is made of triangles of the plane z = height, as wide in pixels at
any distance as its constant says, and they are added in that order, so that
a backend that draws them without the depth test, in their order, puts each
one over the ones before it.

The backends that draw the lists are the `DoomBspNodeRenderer`s of each
adapter (`OpenGL4DoomBspNodeRenderer`...).

C++ port of Java's `vsdk.toolkit.render.doom.DoomBspNodePainter`.
C++ port note: a color or a partition line given by a pointer, nullptr where Java gives null.
*/
class DoomBspNodePainter {
public:
    /// The side of the square of the origin, in pixels
    static constexpr double ORIGIN_SIZE = 14.0;
    /// The thickness of the arrow, of the partition line and of the frames, in pixels
    static constexpr double ARROW_WIDTH = 4.0;
    static constexpr double PARTITION_WIDTH = 2.0;
    static constexpr double FRAME_WIDTH = 2.0;
    /// The length and the width of the head of the arrow, in pixels
    static constexpr double HEAD_LENGTH = 28.0;
    static constexpr double HEAD_WIDTH = 20.0;
    /// The longest head, as a part of the length of the arrow, so that a short arrow keeps a shaft
    static constexpr double HEAD_PROPORTION = 0.5;
    static constexpr int FONT_SIZE = 22;
    /// The distance from the square to the number of the node, and from a corner of a frame to its word, in pixels
    static constexpr double LABEL_GAP = 8.0;

private:
    DoomBspNodePainter();

    static ColorRgb orYellow(const ColorRgb* color);

    static void addFrameLabel(Gizmo2DDrawList* out, const Bounds2Di& bounds,
                              const java::String& text, const ColorRgb& color,
                              double height, Camera* camera);

    static void addAll(Gizmo3DDrawList* out,
                       java::ArrayList<Vector3Dd>* triangles,
                       const ColorRgb& color);

    /**
    The four sides of a box, each one longer by half its width at both ends,
    so that the corners are closed
    */
    static void addFrame(java::ArrayList<Vector3Dd>* triangles,
                         const Bounds2Di& bounds, double height,
                         const CameraRaySampler& view, double near);

    /**
    The shaft and the flat head of the arrow, which ends at the end of the
    direction
    */
    static void addArrow(java::ArrayList<Vector3Dd>* triangles,
                         const DoomBspNode& node, double height,
                         const CameraRaySampler& view, double near);

    static void addQuadrilateral(java::ArrayList<Vector3Dd>* triangles,
                                 double height, const Vector2Dd& a,
                                 const Vector2Dd& b, const Vector2Dd& c,
                                 const Vector2Dd& d);

    static Vector3Dd at(const Vector2Dd& point, double height);

public:
    /**
    Adds the frames, the partition line, the arrow and the square of a node,
    in that order.
    @param out list that receives the triangles, in map units
    @param partition the part of the partition line to draw, or nullptr for
    none
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param rightColor the color of the frame of the right child, or nullptr
    for yellow
    @param leftColor the color of the frame of the left child, or nullptr for
    yellow
    */
    static void paintNode(Gizmo3DDrawList* out, const DoomBspNode& node,
                          const DoomBspPartitionLine* partition, double height,
                          const Camera* camera, const ColorRgb* rightColor,
                          const ColorRgb* leftColor);

    /**
    Adds the number of the node beside its square and the words of its
    frames, or nothing for what is out of the view.
    @param out list that receives the labels, in pixels of the viewport from
    its upper left corner
    @param index the index of the node among the nodes of its map
    @param root whether the node is the root of the tree of its map
    (DoomBspTree)
    @param height the height of the plane of the figure, in map units
    @param camera the camera that shows the map, with its vectors updated
    @param rightColor the color of the word of the right child, or nullptr
    for yellow
    @param leftColor the color of the word of the left child, or nullptr for
    yellow
    */
    static void paintLabels(Gizmo2DDrawList* out, int index, bool root,
                            const DoomBspNode& node, double height,
                            Camera* camera, const ColorRgb* rightColor,
                            const ColorRgb* leftColor);

    /**
    The number of a node, with `(root)` after it for the root
    */
    static java::String getName(int index, bool root);

    /**
    The name of a child of a node, as the drawing of the tree shows it
    (DoomBspTreePainter): the index of a node (`258`), or `s` and the index of
    a sub sector (`s59`)
    @param child the value of `rightChild` or `leftChild`
    */
    static java::String getChildName(int child);

    /**
    The two triangles of a band of the plane from one point to another, as
    wide in pixels at both ends as it is given
    @param capped whether the band goes beyond each point by half its width
    */
    static void addBand(java::ArrayList<Vector3Dd>* triangles,
                        const Vector2Dd& from, const Vector2Dd& to,
                        double height, double width, bool capped,
                        const CameraRaySampler& view, double near);

    /**
    The map units of a pixel at a point of the plane: the same everywhere in
    an orthogonal view, and growing with the distance in a perspective one,
    never nearer than the near plane
    */
    static double unitsPerPixel(const Vector2Dd& point, double height,
                                const CameraRaySampler& view, double near);
};

#endif
