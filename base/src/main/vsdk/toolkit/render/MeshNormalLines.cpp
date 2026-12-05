#include "vsdk/toolkit/render/MeshNormalLines.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

constexpr double MeshNormalLines::VERTEX_NORMAL_SCALE;
constexpr double MeshNormalLines::TRIANGLE_NORMAL_SCALE;
constexpr double MeshNormalLines::NORMAL_START_EPSILON;
constexpr double MeshNormalLines::MINIMUM_SIZE;
const ColorRgb MeshNormalLines::VERTEX_NORMAL_COLOR(1.0, 1.0, 0.0);
const ColorRgb MeshNormalLines::TRIANGLE_NORMAL_COLOR(0.0, 1.0, 1.0);

java::ArrayList<float> MeshNormalLines::buildVertexNormalLines(
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& normals, int vertexCount,
    double characteristicSize)
{
    double size = java::Math::max(MINIMUM_SIZE, characteristicSize);
    float length = (float)(size * VERTEX_NORMAL_SCALE);
    float epsilon = (float)(size * NORMAL_START_EPSILON);
    java::ArrayList<float> lines;

    lines.ensureCapacity((long)vertexCount * 6);
    for ( int i = 0; i < vertexCount; i++ ) {
        int k = i * 3;
        addLine(lines,
            positions.get(k) + normals.get(k) * epsilon,
            positions.get(k + 1) + normals.get(k + 1) * epsilon,
            positions.get(k + 2) + normals.get(k + 2) * epsilon,
            normals.get(k), normals.get(k + 1), normals.get(k + 2), length);
    }
    return lines;
}

java::ArrayList<float> MeshNormalLines::buildTriangleNormalLines(
    const java::ArrayList<float>& positions, int vertexCount,
    double characteristicSize)
{
    double size = java::Math::max(MINIMUM_SIZE, characteristicSize);
    float length = (float)(size * TRIANGLE_NORMAL_SCALE);
    float epsilon = (float)(size * NORMAL_START_EPSILON);
    int triangleCount = vertexCount / 3;
    java::ArrayList<float> lines;
    const java::ArrayList<float>& p = positions;

    lines.ensureCapacity((long)triangleCount * 6);
    for ( int t = 0; t < triangleCount; t++ ) {
        int k = t * 9;
        float cx = (p.get(k) + p.get(k + 3) + p.get(k + 6)) / 3.0f;
        float cy = (p.get(k + 1) + p.get(k + 4) + p.get(k + 7)) / 3.0f;
        float cz = (p.get(k + 2) + p.get(k + 5) + p.get(k + 8)) / 3.0f;
        float ux = p.get(k + 3) - p.get(k);
        float uy = p.get(k + 4) - p.get(k + 1);
        float uz = p.get(k + 5) - p.get(k + 2);
        float vx = p.get(k + 6) - p.get(k);
        float vy = p.get(k + 7) - p.get(k + 1);
        float vz = p.get(k + 8) - p.get(k + 2);
        float nx = uy * vz - uz * vy;
        float ny = uz * vx - ux * vz;
        float nz = ux * vy - uy * vx;
        float norm = (float)java::Math::sqrt(nx * nx + ny * ny + nz * nz);

        if ( norm <= 1e-12f ) {
            nx = 0.0f;
            ny = 0.0f;
            nz = 1.0f;
        }
        else {
            nx /= norm;
            ny /= norm;
            nz /= norm;
        }
        if ( nx * cx + ny * cy + nz * cz < 0.0f ) {
            nx = -nx;
            ny = -ny;
            nz = -nz;
        }
        addLine(lines, cx + nx * epsilon, cy + ny * epsilon,
            cz + nz * epsilon, nx, ny, nz, length);
    }
    return lines;
}

java::ArrayList<float> MeshNormalLines::buildUniformColors(int vertexCount,
    const ColorRgb& color)
{
    java::ArrayList<float> colors;

    colors.ensureCapacity((long)vertexCount * 3);
    for ( int i = 0; i < vertexCount; i++ ) {
        colors.add((float)color.getR());
        colors.add((float)color.getG());
        colors.add((float)color.getB());
    }
    return colors;
}

void MeshNormalLines::addLine(java::ArrayList<float>& lines, float sx,
    float sy, float sz, float nx, float ny, float nz, float length)
{
    lines.add(sx);
    lines.add(sy);
    lines.add(sz);
    lines.add(sx + nx * length);
    lines.add(sy + ny * length);
    lines.add(sz + nz * length);
}
