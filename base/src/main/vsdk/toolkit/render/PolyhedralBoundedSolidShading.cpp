#include "vsdk/toolkit/render/PolyhedralBoundedSolidShading.h"

#include <cmath>
#include <cstdio>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/validation/_PolyhedralBoundedSolidFaceValidator.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"

constexpr double PolyhedralBoundedSolidShading::VERTEX_KEY_QUANTIZATION;

bool PolyhedralBoundedSolidShading::isShadedFace(
    _PolyhedralBoundedSolidFace* face)
{
    return face != nullptr &&
        !_PolyhedralBoundedSolidFaceValidator::isSurfaceDegenerate(face) &&
        face->hasContainingPlane();
}

Vector3Dd PolyhedralBoundedSolidShading::calculateFaceNormal(
    _PolyhedralBoundedSolidFace* face)
{
    // C++ port note: the plane of `getContainingPlane` is owned by the caller
    return face->containingPlaneNormal().normalized();
}

/** Java's `Math.round`: the closest integer, halves rounded up */
long long PolyhedralBoundedSolidShading::quantize(double value)
{
    return (long long)std::floor(value * VERTEX_KEY_QUANTIZATION + 0.5);
}

java::String PolyhedralBoundedSolidShading::vertexKey(double x, double y,
                                                      double z)
{
    char key[96];

    snprintf(key, sizeof(key), "%lld,%lld,%lld", quantize(x), quantize(y),
             quantize(z));
    return java::String(key);
}

PolyhedralBoundedSolidShading::VertexNormals
PolyhedralBoundedSolidShading::buildSmoothedVertexNormals(
    PolyhedralBoundedSolid* solid)
{
    VertexNormals incidentNormals;

    if ( solid == nullptr ) {
        return incidentNormals;
    }
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        if ( !isShadedFace(face) ) {
            continue;
        }
        Vector3Dd faceNormal = face->containingPlaneNormal();
        if ( faceNormal.length() <= VSDK::EPSILON ) {
            continue;
        }
        faceNormal = faceNormal.normalized();

        for ( long j = 0; j < face->boundariesList.size(); j++ ) {
            _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(j);
            if ( loop == nullptr || loop->boundaryStartHalfEdge == nullptr ) {
                continue;
            }
            _PolyhedralBoundedSolidHalfEdge* start =
                loop->boundaryStartHalfEdge;
            _PolyhedralBoundedSolidHalfEdge* he = start;
            do {
                if ( he->startingVertex != nullptr ) {
                    const Vector3Dd& p = he->startingVertex->position;
                    java::String key = vertexKey(p.x(), p.y(), p.z());
                    java::ArrayList<Vector3Dd>* current =
                        incidentNormals.get(key);
                    if ( current == nullptr ) {
                        incidentNormals.put(key,
                            java::ArrayList<Vector3Dd>());
                        current = incidentNormals.get(key);
                    }
                    current->add(faceNormal);
                }
                he = he->next();
            } while ( he != nullptr && he != start );
        }
    }
    return incidentNormals;
}

Vector3Dd PolyhedralBoundedSolidShading::resolveVertexNormal(
    const VertexNormals* vertexNormals, double x, double y, double z,
    const Vector3Dd& fallback, double smoothingThresholdDegrees)
{
    if ( vertexNormals == nullptr || vertexNormals->isEmpty() ) {
        return fallback;
    }
    const java::ArrayList<Vector3Dd>* incidentNormals =
        vertexNormals->get(vertexKey(x, y, z));
    if ( incidentNormals == nullptr || incidentNormals->isEmpty() ) {
        return fallback;
    }
    double clampedThreshold = java::Math::max(0.0,
        java::Math::min(180.0, smoothingThresholdDegrees));
    double cosineThreshold =
        java::Math::cos(java::Math::toRadians(clampedThreshold));
    Vector3Dd sum(0, 0, 0);
    int count = 0;

    for ( long i = 0; i < incidentNormals->size(); i++ ) {
        const Vector3Dd& candidate = incidentNormals->get(i);
        if ( candidate.length() <= VSDK::EPSILON ) {
            continue;
        }
        Vector3Dd normalizedCandidate = candidate.normalized();
        if ( fallback.dotProduct(normalizedCandidate) >= cosineThreshold ) {
            sum = sum.add(normalizedCandidate);
            count++;
        }
    }
    if ( count == 0 || sum.length() <= VSDK::EPSILON ) {
        return fallback;
    }
    return sum.normalized();
}

PolyhedralBoundedSolidShading::FlatShadedTriangles::FlatShadedTriangles(
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& colors)
    : positions(positions), colors(colors)
{
}

const java::ArrayList<float>&
PolyhedralBoundedSolidShading::FlatShadedTriangles::getPositions() const
{
    return positions;
}

const java::ArrayList<float>&
PolyhedralBoundedSolidShading::FlatShadedTriangles::getColors() const
{
    return colors;
}

PolyhedralBoundedSolidShading::FlatShadedTriangles
PolyhedralBoundedSolidShading::buildFlatShadedTriangles(
    const java::ArrayList<float>& positions,
    const java::ArrayList<float>& normals, const Matrix4x4d& modelMatrix,
    const Matrix4x4d& modelMatrixInverseTranspose,
    const SimpleMaterial& material, const java::ArrayList<Light*>* lights,
    const Vector3Dd* cameraPosition)
{
    java::ArrayList<float> outPositions;
    java::ArrayList<float> outColors;

    if ( positions.size() < 12 || normals.size() < 9 ) {
        return FlatShadedTriangles(outPositions, outColors);
    }
    long count = java::Math::min(positions.size() / 12, normals.size() / 9);
    outPositions.ensureCapacity(count * 9);
    outColors.ensureCapacity(count * 9);

    for ( long t = 0; t < count; t++ ) {
        long pos = t * 12;
        long normal = t * 9;
        Vector3Dd p0(positions.get(pos), positions.get(pos + 1),
            positions.get(pos + 2));
        Vector3Dd p1(positions.get(pos + 4), positions.get(pos + 5),
            positions.get(pos + 6));
        Vector3Dd p2(positions.get(pos + 8), positions.get(pos + 9),
            positions.get(pos + 10));
        Vector3Dd centroidLocal = p0.add(p1).add(p2).multiply(1.0 / 3.0);
        Vector3Dd centroidGlobal = modelMatrix.multiply(centroidLocal);
        Vector3Dd normalLocal = Vector3Dd(normals.get(normal),
            normals.get(normal + 1), normals.get(normal + 2)).normalized();
        Vector4Dd normalGlobal4 = modelMatrixInverseTranspose.multiply(
            Vector4Dd(normalLocal.x(), normalLocal.y(), normalLocal.z(),
                0.0));
        Vector3Dd normalGlobal = Vector3Dd(normalGlobal4.x(),
            normalGlobal4.y(), normalGlobal4.z()).normalized();
        ColorRgb color = evaluateFlatColor(centroidGlobal, normalGlobal,
            material, lights, cameraPosition);
        const Vector3Dd corners[3] = { p0, p1, p2 };

        for ( int k = 0; k < 3; k++ ) {
            outPositions.add((float)corners[k].x());
            outPositions.add((float)corners[k].y());
            outPositions.add((float)corners[k].z());
            outColors.add((float)color.r());
            outColors.add((float)color.g());
            outColors.add((float)color.b());
        }
    }
    return FlatShadedTriangles(outPositions, outColors);
}

ColorRgb PolyhedralBoundedSolidShading::evaluateFlatColor(
    const Vector3Dd& pointGlobal, const Vector3Dd& normalGlobal,
    const SimpleMaterial& material, const java::ArrayList<Light*>* lights,
    const Vector3Dd* cameraPosition)
{
    Vector3Dd normal = normalGlobal;
    Vector3Dd viewDir = cameraPosition != nullptr
        ? cameraPosition->subtract(pointGlobal)
        : Vector3Dd(0, 0, 1);
    if ( viewDir.length() > VSDK::EPSILON ) {
        viewDir = viewDir.normalized();
        if ( normal.dotProduct(viewDir) < 0.0 ) {
            normal = normal.multiply(-1.0);
        }
    }

    ColorRgb ambient = material.getAmbient();
    ColorRgb diffuse = material.getDiffuse();
    ColorRgb specular = material.getSpecular();
    double r = ambient.r();
    double g = ambient.g();
    double b = ambient.b();

    if ( lights != nullptr ) {
        for ( long i = 0; i < lights->size(); i++ ) {
            Light* light = lights->get(i);
            Vector3Dd lightDir = light->getPosition().subtract(pointGlobal);
            if ( lightDir.length() <= VSDK::EPSILON ) {
                continue;
            }
            lightDir = lightDir.normalized();
            double ndotl = java::Math::max(normal.dotProduct(lightDir), 0.0);
            Vector3Dd reflection = normal.multiply(2.0 * ndotl)
                .subtract(lightDir);
            double spec = 0.0;
            if ( ndotl > 0.0 && viewDir.length() > VSDK::EPSILON &&
                 reflection.length() > VSDK::EPSILON ) {
                spec = java::Math::pow(java::Math::max(reflection.normalized()
                    .dotProduct(viewDir), 0.0),
                    material.getPhongExponent());
            }
            ColorRgb lightColor = light->getEmission();
            r += lightColor.r() * diffuse.r() * ndotl +
                lightColor.r() * specular.r() * spec;
            g += lightColor.g() * diffuse.g() * ndotl +
                lightColor.g() * specular.g() * spec;
            b += lightColor.b() * diffuse.b() * ndotl +
                lightColor.b() * specular.b() * spec;
        }
    }
    return ColorRgb(clamp01(r), clamp01(g), clamp01(b));
}

double PolyhedralBoundedSolidShading::clamp01(double value)
{
    if ( value < 0.0 ) {
        return 0.0;
    }
    if ( value > 1.0 ) {
        return 1.0;
    }
    return value;
}
