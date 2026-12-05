#ifndef __MD2_FRAME_BUILDER__
#define __MD2_FRAME_BUILDER__

#include "java/util/ArrayList.h"

class Md2Mesh;

/**
Builds the triangles of the current pose of an animated `Md2Mesh`, shared by
every adapter that draws it: the pose interpolates linearly the positions
and normals (from `Md2Mesh::anorms`) between the current key frame of the
current animation and the next one (the animation loops), at the fraction
of the frame given by the elapsed time.

The triangles come from the OpenGL commands of the model (its strips first,
then its fans) when it has them, else from its triangle list. The texture
coordinate v is flipped (1 - v), as images are stored top down.

C++ counterpart of Java's `vsdk.toolkit.render.Md2FrameBuilder`. C++ port
notes: `selectFrames` writes its three values to an output array, and
`buildFrame` returns a new `Frame` owned by the caller.
*/
class Md2FrameBuilder {
public:
    /**
    Vertex arrays of a pose: three consecutive vertices make a triangle.
    */
    class Frame {
    private:
        java::ArrayList<float> positions;
        java::ArrayList<float> normals;
        java::ArrayList<float> uvs;

    public:
        Frame(const java::ArrayList<float>& positions,
              const java::ArrayList<float>& normals,
              const java::ArrayList<float>& uvs);

        /** @return x, y, z of each vertex */
        const java::ArrayList<float>& getPositions() const;

        /** @return interpolated (not normalized) normal of each vertex */
        const java::ArrayList<float>& getNormals() const;

        /** @return u, v of each vertex */
        const java::ArrayList<float>& getUvs() const;

        int getVertexCount() const;
    };

    /**
    @param mesh an animated model
    @param outSelection receives the key frame of the pose, the next key
    frame and the fraction of the way between them (as a float), as
    {frame, nextFrame, t}
    */
    static void selectFrames(Md2Mesh* mesh, float outSelection[3]);

    /**
    @param mesh an animated model
    @return the triangles of its current pose (a new frame, owned by the
    caller), or null if it has no frames
    */
    static Frame* buildFrame(Md2Mesh* mesh);

private:
    Md2FrameBuilder();

    static int countVertices(const Md2Mesh* mesh);

    /**
    Fills the arrays of a pose, one vertex at a time.
    */
    class Interpolation {
    private:
        const java::ArrayList<float>& verts;
        const java::ArrayList<float>& nextVerts;
        const java::ArrayList<short>& normalIdx;
        const java::ArrayList<short>& nextNormalIdx;
        float interpolationFactor;

    public:
        java::ArrayList<float> positions;
        java::ArrayList<float> normals;
        java::ArrayList<float> uvs;

        Interpolation(const java::ArrayList<float>& verts,
                      const java::ArrayList<float>& nextVerts,
                      const java::ArrayList<short>& normalIdx,
                      const java::ArrayList<short>& nextNormalIdx,
                      float interpolationFactor, int vertexCount);

        void add(int vIndex, float u, float v);
    };
};

#endif
