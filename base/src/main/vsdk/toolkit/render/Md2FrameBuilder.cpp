#include "vsdk/toolkit/render/Md2FrameBuilder.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"

Md2FrameBuilder::Frame::Frame(const java::ArrayList<float>& positions,
                              const java::ArrayList<float>& normals,
                              const java::ArrayList<float>& uvs)
    : positions(positions), normals(normals), uvs(uvs)
{
}

const java::ArrayList<float>& Md2FrameBuilder::Frame::getPositions() const
{
    return positions;
}

const java::ArrayList<float>& Md2FrameBuilder::Frame::getNormals() const
{
    return normals;
}

const java::ArrayList<float>& Md2FrameBuilder::Frame::getUvs() const
{
    return uvs;
}

int Md2FrameBuilder::Frame::getVertexCount() const
{
    return (int)(positions.size() / 3);
}

void Md2FrameBuilder::selectFrames(Md2Mesh* mesh, float outSelection[3])
{
    short animStartEnd[2] = {0, 0};

    mesh->returnStartEndAnim(mesh->getCurrentAnimationInd(), animStartEnd);
    float t = mesh->getElapsedTimeSeg() / mesh->getFrameTimeSeg();
    int length = (animStartEnd[1] - animStartEnd[0] + 1);
    if ( length <= 0 ) {
        length = 1;
    }
    int frame = ((int)t % length) + animStartEnd[0];
    t = t - (int)t;
    int nextFrame = (frame == animStartEnd[1]) ? animStartEnd[0] : frame + 1;
    outSelection[0] = (float)frame;
    outSelection[1] = (float)nextFrame;
    outSelection[2] = t;
}

Md2FrameBuilder::Frame* Md2FrameBuilder::buildFrame(Md2Mesh* mesh)
{
    if ( mesh == nullptr || mesh->frameVertices.isEmpty() ||
         mesh->frameNormalIndices.isEmpty() ) {
        return nullptr;
    }
    float selection[3];
    selectFrames(mesh, selection);
    int frame = (int)selection[0];
    int nextFrame = (int)selection[1];
    float t = selection[2];
    Interpolation in(mesh->frameVertices.get(frame),
        mesh->frameVertices.get(nextFrame),
        mesh->frameNormalIndices.get(frame),
        mesh->frameNormalIndices.get(nextFrame), t,
        countVertices(mesh));

    if ( !mesh->glCmdVertIndexStrip.isEmpty() ||
         !mesh->glCmdVertIndexFan.isEmpty() ) {
        for ( long i = 0; i < mesh->glCmdVertIndexStrip.size(); i++ ) {
            const java::ArrayList<int>& strip = mesh->glCmdVertIndexStrip.get(i);
            const java::ArrayList<float>& uv = mesh->glCmdTexCoordsStrip.get(i);
            for ( int j = 2; j < (int)strip.size(); j++ ) {
                // Every other triangle of a strip is turned around
                int ia = ((j & 1) == 0) ? j - 2 : j - 1;
                int ib = ((j & 1) == 0) ? j - 1 : j - 2;
                in.add(strip.get(ia), uv.get(ia * 2), uv.get(ia * 2 + 1));
                in.add(strip.get(ib), uv.get(ib * 2), uv.get(ib * 2 + 1));
                in.add(strip.get(j), uv.get(j * 2), uv.get(j * 2 + 1));
            }
        }
        for ( long i = 0; i < mesh->glCmdVertIndexFan.size(); i++ ) {
            const java::ArrayList<int>& fan = mesh->glCmdVertIndexFan.get(i);
            const java::ArrayList<float>& uv = mesh->glCmdTexCoordsFan.get(i);
            for ( int j = 2; j < (int)fan.size(); j++ ) {
                in.add(fan.get(0), uv.get(0), uv.get(1));
                in.add(fan.get(j - 1), uv.get((j - 1) * 2),
                    uv.get((j - 1) * 2 + 1));
                in.add(fan.get(j), uv.get(j * 2), uv.get(j * 2 + 1));
            }
        }
    }
    else {
        for ( int i = 0; i < mesh->numTriangles; i++ ) {
            for ( int j = 0; j < 3; j++ ) {
                int vIndex = mesh->triangles.get(i * 2).get(j);
                int tIndex = mesh->triangles.get(i * 2 + 1).get(j);
                in.add(vIndex, mesh->texCoords.get(tIndex * 2),
                    mesh->texCoords.get(tIndex * 2 + 1));
            }
        }
    }
    return new Frame(in.positions, in.normals, in.uvs);
}

/**
@return number of vertices of the triangles of the model
*/
int Md2FrameBuilder::countVertices(const Md2Mesh* mesh)
{
    int count = 0;

    if ( !mesh->glCmdVertIndexStrip.isEmpty() ||
         !mesh->glCmdVertIndexFan.isEmpty() ) {
        for ( long i = 0; i < mesh->glCmdVertIndexStrip.size(); i++ ) {
            count += java::Math::max(0,
                (int)mesh->glCmdVertIndexStrip.get(i).size() - 2) * 3;
        }
        for ( long i = 0; i < mesh->glCmdVertIndexFan.size(); i++ ) {
            count += java::Math::max(0,
                (int)mesh->glCmdVertIndexFan.get(i).size() - 2) * 3;
        }
        return count;
    }
    return mesh->numTriangles * 3;
}

Md2FrameBuilder::Interpolation::Interpolation(
    const java::ArrayList<float>& verts,
    const java::ArrayList<float>& nextVerts,
    const java::ArrayList<short>& normalIdx,
    const java::ArrayList<short>& nextNormalIdx, float interpolationFactor, int vertexCount)
    : verts(verts), nextVerts(nextVerts), normalIdx(normalIdx),
      nextNormalIdx(nextNormalIdx), interpolationFactor(interpolationFactor), positions(), normals(), uvs()
{
    positions.ensureCapacity(vertexCount * 3);
    normals.ensureCapacity(vertexCount * 3);
    uvs.ensureCapacity(vertexCount * 2);
}

void Md2FrameBuilder::Interpolation::add(int vIndex, float u, float v)
{
    int vi3 = vIndex * 3;
    const float* normal = Md2Mesh::anorms[normalIdx.get(vIndex)];
    const float* normalN = Md2Mesh::anorms[nextNormalIdx.get(vIndex)];

    for ( int k = 0; k < 3; k++ ) {
        positions.add(verts.get(vi3 + k) +
            interpolationFactor * (nextVerts.get(vi3 + k) - verts.get(vi3 + k)));
        normals.add(normal[k] + interpolationFactor * (normalN[k] - normal[k]));
    }
    uvs.add(u);
    uvs.add(1.0f - v);
}
