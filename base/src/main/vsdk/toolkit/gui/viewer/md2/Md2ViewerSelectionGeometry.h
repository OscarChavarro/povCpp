#ifndef __MD2_VIEWER_SELECTION_GEOMETRY__
#define __MD2_VIEWER_SELECTION_GEOMETRY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerCornerLabel.h"

class Md2Mesh;
class Md2ViewerSelection;

/**
What an MD2 viewer draws for a selection in the pose being shown: the
selected triangles, their edges, the labels of their vertices, a line that
describes the selection, its center, and the direction it faces.

The positions and the vertex normals interpolate the two key frames of the
pose as `Md2FrameBuilder` does, so the highlight stays on the animated model;
strips and fans are expanded into triangles with its windings.

It has no technology: the adapters of each graphics library draw it.

C++ port of Java's `vsdk.toolkit.gui.viewer.md2.Md2ViewerSelectionGeometry`.
C++ port notes: `build` gives a new geometry, owned by the caller; the
arrays are `java::ArrayList`s; and `getNormal` gives a pointer to the
normal of the geometry, null when it has none.
*/
class Md2ViewerSelectionGeometry {
public:
    /// Which strip or fan an OpenGL command is
    class CommandList {
    private:
        bool strip;
        int index;

    public:
        CommandList(bool strip, int index);

        /// True for a triangle strip, false for a fan
        bool isStrip() const;

        /// The index in `glCmdVertIndexStrip` or `glCmdVertIndexFan`
        int getIndex() const;
    };

    /// x, y, z of the three vertices of each selected triangle
    const java::ArrayList<float>& getTriangles() const;

    /// x, y, z of the two ends of each edge, three edges per triangle
    const java::ArrayList<float>& getEdges() const;

    /// The labels of the vertices; none for a command of many vertices
    const java::ArrayList<Md2ViewerCornerLabel>& getCorners() const;

    /// The line of the HUD that describes the selection
    const java::String& getDescription() const;

    /// The mean of the vertices of the selection
    const Vector3Dd& getCenter() const;

    /**
    The unit vector the selection faces, from its center toward a viewer
    that sees its outer side; null when its triangles have no area.
    */
    const Vector3Dd* getNormal() const;

    /**
    @return the geometry of the selection in the current pose (new, owned by
    the caller), or null when the model has no frames
    */
    static Md2ViewerSelectionGeometry* build(Md2Mesh* mesh,
        const Md2ViewerSelection& selection);

    /**
    Which strip or fan an OpenGL command is: its kind and its index in the
    list of that kind.
    */
    static CommandList commandList(const Md2Mesh* mesh, int command);

private:
    static const int MAX_COMMAND_LABELS = 16;
    static const double MIN_NORMAL_LENGTH;

    /// Positions and normals of the vertices of the model in the pose being shown
    class Pose {
    private:
        const java::ArrayList<float>& from;
        const java::ArrayList<float>& to;
        const java::ArrayList<short>& fromNormals;
        const java::ArrayList<short>& toNormals;
        float fraction;

        float lerp(float a, float b) const;

    public:
        Pose(const java::ArrayList<float>& from,
             const java::ArrayList<float>& to,
             const java::ArrayList<short>& fromNormals,
             const java::ArrayList<short>& toNormals, float fraction);

        Vector3Dd position(int vertex) const;
        Vector3Dd normal(int vertex) const;
    };

    java::ArrayList<float> triangles;
    java::ArrayList<float> edges;
    java::ArrayList<Md2ViewerCornerLabel> corners;
    java::String description;
    Vector3Dd center;
    Vector3Dd normal;
    bool hasNormal;

    Md2ViewerSelectionGeometry(const java::ArrayList<float>& triangles,
        const java::ArrayList<float>& edges,
        const java::ArrayList<Md2ViewerCornerLabel>& corners,
        const java::String& description, const Vector3Dd& center,
        const Vector3Dd* normal);

    /// @return a new pose, owned by the caller
    static Pose* pose(Md2Mesh* mesh);
    static Md2ViewerSelectionGeometry* triangle(const Md2Mesh* mesh,
        const Md2ViewerSelection& selection, const Pose& pose);
    static Md2ViewerSelectionGeometry* command(const Md2Mesh* mesh,
        const Md2ViewerSelection& selection, const Pose& pose);
    static Md2ViewerSelectionGeometry* of(const Pose& pose,
        const java::ArrayList< java::ArrayList<int> >& triangles,
        const java::ArrayList<int>& vertices,
        const java::ArrayList<Md2ViewerCornerLabel>& corners,
        const java::String& description);
    static Vector3Dd outerNormal(const Pose& pose,
        const java::ArrayList<int>& triangle, const Vector3Dd points[3]);
    static void put(java::ArrayList<float>& target, long offset,
                    const Vector3Dd& p);
    static java::String join(const java::ArrayList<int>& values);
    static java::ArrayList<int> threeOf(int a, int b, int c);
};

#endif
