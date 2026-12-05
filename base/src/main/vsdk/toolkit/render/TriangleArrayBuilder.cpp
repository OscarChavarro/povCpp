#include <algorithm>
#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/TriangleArrayBuilder.h"

namespace {

/// Smallest length or radius taken as non zero
const double EPSILON = 1e-12;
/// Floats of a vertex without and with tangent frames
const int BASIC_VERTEX_SIZE = 8;
const int FULL_VERTEX_SIZE = 14;

}

TriangleArrayBuilder::TriangleArrays::TriangleArrays(
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& normals, const java::ArrayList<float>& uvs,
    const java::ArrayList<float>& tangents,
    const java::ArrayList<float>& biNormals, int frontVertexCount,
    double characteristicSize)
    : positions(positions), normals(normals), uvs(uvs), tangents(tangents),
      biNormals(biNormals), frontVertexCount(frontVertexCount),
      characteristicSize(characteristicSize)
{
}

TriangleArrayBuilder::TriangleArrayBuilder(double inCharacteristicSize,
                                           bool inWithTangentFrames)
    : meshCharacteristicSize(inCharacteristicSize),
      withTangentFrames(inWithTangentFrames), doubleSided(false)
{
}

double TriangleArrayBuilder::characteristicSize(const double* minmax)
{
    double size = 1.0;
    if ( minmax != nullptr ) {
        size = std::max(std::fabs(minmax[3] - minmax[0]),
            std::max(std::fabs(minmax[4] - minmax[1]),
                     std::fabs(minmax[5] - minmax[2])));
    }
    return size;
}

int TriangleArrayBuilder::vertexSize() const
{
    return withTangentFrames ? FULL_VERTEX_SIZE : BASIC_VERTEX_SIZE;
}

void TriangleArrayBuilder::addTriangle(
    const Vector3Dd& p0, const Vector3Dd& n0, double u0, double v0,
    const Vector3Dd& p1, const Vector3Dd& n1, double u1, double v1,
    const Vector3Dd& p2, const Vector3Dd& n2, double u2, double v2)
{
    addVertex(p0, n0, u0, v0);
    addVertex(p1, n1, u1, v1);
    addVertex(p2, n2, u2, v2);
}

void TriangleArrayBuilder::addQuad(
    const Vector3Dd& p0, const Vector3Dd& n0, double u0, double v0,
    const Vector3Dd& p1, const Vector3Dd& n1, double u1, double v1,
    const Vector3Dd& p2, const Vector3Dd& n2, double u2, double v2,
    const Vector3Dd& p3, const Vector3Dd& n3, double u3, double v3)
{
    addTriangle(p0, n0, u0, v0, p1, n1, u1, v1, p2, n2, u2, v2);
    addTriangle(p0, n0, u0, v0, p2, n2, u2, v2, p3, n3, u3, v3);
}

void TriangleArrayBuilder::addFrustum(double z0, double r0, double z1,
                                      double r1, int slices)
{
    double dz = z1 - z0;
    double dr = r0 - r1;
    double normalLength = std::sqrt(dz * dz + dr * dr);

    if ( normalLength < EPSILON || (r0 < EPSILON && r1 < EPSILON) ) {
        return;
    }
    double nz = dr / normalLength;
    double nr = dz / normalLength;

    for ( int i = 0; i < slices; i++ ) {
        double a0 = 2 * java::Math::PI * i / slices;
        double a1 = 2 * java::Math::PI * (i + 1) / slices;
        double c0 = std::cos(a0);
        double s0 = std::sin(a0);
        double c1 = std::cos(a1);
        double s1 = std::sin(a1);
        Vector3Dd n0(nr * c0, nr * s0, nz);
        Vector3Dd n1(nr * c1, nr * s1, nz);
        double u0 = (double)i / slices;
        double u1 = (double)(i + 1) / slices;

        if ( r1 < EPSILON ) {
            Vector3Dd apex(0, 0, z1);
            Vector3Dd nApex(nr * std::cos((a0 + a1) / 2),
                            nr * std::sin((a0 + a1) / 2), nz);
            addTriangle(
                Vector3Dd(r0 * c0, r0 * s0, z0), n0, u0, 0,
                Vector3Dd(r0 * c1, r0 * s1, z0), n1, u1, 0,
                apex, nApex, (u0 + u1) / 2, 1);
        }
        else if ( r0 < EPSILON ) {
            Vector3Dd apex(0, 0, z0);
            Vector3Dd nApex(nr * std::cos((a0 + a1) / 2),
                            nr * std::sin((a0 + a1) / 2), nz);
            addTriangle(apex, nApex, (u0 + u1) / 2, 0,
                Vector3Dd(r1 * c1, r1 * s1, z1), n1, u1, 1,
                Vector3Dd(r1 * c0, r1 * s0, z1), n0, u0, 1);
        }
        else {
            addQuad(
                Vector3Dd(r0 * c0, r0 * s0, z0), n0, u0, 0,
                Vector3Dd(r0 * c1, r0 * s1, z0), n1, u1, 0,
                Vector3Dd(r1 * c1, r1 * s1, z1), n1, u1, 1,
                Vector3Dd(r1 * c0, r1 * s0, z1), n0, u0, 1);
        }
    }
}

void TriangleArrayBuilder::addDisk(double z, double innerRadius,
                                   double outerRadius, bool facingUp,
                                   int slices)
{
    if ( outerRadius <= innerRadius || outerRadius < EPSILON ) {
        return;
    }
    Vector3Dd n(0, 0, facingUp ? 1 : -1);

    for ( int i = 0; i < slices; i++ ) {
        double a0 = 2 * java::Math::PI * i / slices;
        double a1 = 2 * java::Math::PI * (i + 1) / slices;
        double c0 = std::cos(a0);
        double s0 = std::sin(a0);
        double c1 = std::cos(a1);
        double s1 = std::sin(a1);
        Vector3Dd o0(outerRadius * c0, outerRadius * s0, z);
        Vector3Dd o1(outerRadius * c1, outerRadius * s1, z);
        double uo0 = 0.5 + 0.5 * c0;
        double vo0 = 0.5 + 0.5 * s0;
        double uo1 = 0.5 + 0.5 * c1;
        double vo1 = 0.5 + 0.5 * s1;

        if ( innerRadius < EPSILON ) {
            Vector3Dd center(0, 0, z);
            if ( facingUp ) {
                addTriangle(center, n, 0.5, 0.5, o0, n, uo0, vo0, o1, n, uo1, vo1);
            }
            else {
                addTriangle(center, n, 0.5, 0.5, o1, n, uo1, vo1, o0, n, uo0, vo0);
            }
        }
        else {
            Vector3Dd i0(innerRadius * c0, innerRadius * s0, z);
            Vector3Dd i1(innerRadius * c1, innerRadius * s1, z);
            if ( facingUp ) {
                addQuad(i0, n, 0.5, 0.5, o0, n, uo0, vo0, o1, n, uo1, vo1,
                        i1, n, 0.5, 0.5);
            }
            else {
                addQuad(i0, n, 0.5, 0.5, i1, n, 0.5, 0.5, o1, n, uo1, vo1,
                        o0, n, uo0, vo0);
            }
        }
    }
}

void TriangleArrayBuilder::setDoubleSided(bool inDoubleSided)
{
    doubleSided = inDoubleSided;
}

TriangleArrayBuilder::TriangleArrays TriangleArrayBuilder::buildArrays() const
{
    int size = vertexSize();
    int frontCount = (int)(vertices.size() / size);
    int count = doubleSided ? 2 * (frontCount / 3) * 3 + frontCount % 3 : frontCount;
    java::ArrayList<float> positions;
    java::ArrayList<float> normals;
    java::ArrayList<float> uvs;
    java::ArrayList<float> tangents;
    java::ArrayList<float> biNormals;

    positions.ensureCapacity((long)count * 3);
    normals.ensureCapacity((long)count * 3);
    uvs.ensureCapacity((long)count * 2);
    if ( withTangentFrames ) {
        tangents.ensureCapacity((long)count * 3);
        biNormals.ensureCapacity((long)count * 3);
    }

    // The front sides, then (if double sided) a back side copy of the
    // triangles: vertices in reverse order and all vectors negated
    for ( int pass = 0; pass < (doubleSided ? 2 : 1); pass++ ) {
        float sign = pass == 0 ? 1.0f : -1.0f;
        int n = pass == 0 ? frontCount : (frontCount / 3) * 3;

        for ( int j = 0; j < n; j++ ) {
            int i = pass == 0 ? j : (j / 3) * 3 + 2 - j % 3;
            const float* v = &vertices.get((long)i * size);

            for ( int c = 0; c < 3; c++ ) {
                positions.add(v[c]);
            }
            for ( int c = 3; c < 6; c++ ) {
                normals.add(sign * v[c]);
            }
            uvs.add(v[6]);
            uvs.add(v[7]);
            if ( withTangentFrames ) {
                for ( int c = 8; c < 11; c++ ) {
                    tangents.add(sign * v[c]);
                }
                for ( int c = 11; c < 14; c++ ) {
                    biNormals.add(sign * v[c]);
                }
            }
        }
    }
    return TriangleArrays(positions, normals, uvs, tangents, biNormals,
        frontCount, meshCharacteristicSize);
}

/**
Keeps a vertex: x y z, nx ny nz, u v and, with tangent frames,
tx ty tz, bx by bz.
*/
void TriangleArrayBuilder::addVertex(const Vector3Dd& p, const Vector3Dd& n,
                                     double u, double v)
{
    Vector3Dd normal = n.normalized();

    vertices.add((float)p.x());
    vertices.add((float)p.y());
    vertices.add((float)p.z());
    vertices.add((float)normal.x());
    vertices.add((float)normal.y());
    vertices.add((float)normal.z());
    vertices.add((float)u);
    vertices.add((float)v);
    if ( !withTangentFrames ) {
        return;
    }
    Vector3Dd reference = std::fabs(normal.z()) < 0.9 ?
        Vector3Dd(0, 0, 1) : Vector3Dd(1, 0, 0);
    Vector3Dd tangent = reference.crossProduct(normal).normalized();
    Vector3Dd binormal = normal.crossProduct(tangent).normalized();

    vertices.add((float)tangent.x());
    vertices.add((float)tangent.y());
    vertices.add((float)tangent.z());
    vertices.add((float)binormal.x());
    vertices.add((float)binormal.y());
    vertices.add((float)binormal.z());
}
