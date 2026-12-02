#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
TriangleStripMesh::TriangleStripMesh() : name("default") {}

double* TriangleStripMesh::calculateMinMaxPositions() const
{
    double* minMax = new double[6];
    double minX = 1e308, minY = 1e308, minZ = 1e308;
    double maxX = -1e308, maxY = -1e308, maxZ = -1e308;

    for (long int i = 0; i < vertexes.size(); i++) {
        double x = vertexes.get(i).getPosition().x();
        double y = vertexes.get(i).getPosition().y();
        double z = vertexes.get(i).getPosition().z();
        if (x < minX) minX = x;
        if (y < minY) minY = y;
        if (z < minZ) minZ = z;
        if (x > maxX) maxX = x;
        if (y > maxY) maxY = y;
        if (z > maxZ) maxZ = z;
    }
    minMax[0]=minX; minMax[1]=minY; minMax[2]=minZ;
    minMax[3]=maxX; minMax[4]=maxY; minMax[5]=maxZ;
    return minMax;
}

double* TriangleStripMesh::getMinMax() const { return calculateMinMaxPositions(); }

const java::ArrayList<Vertex>& TriangleStripMesh::getVertexes() const { return vertexes; }
Vertex TriangleStripMesh::getVertexAt(int index) const { return vertexes.get(index); }
void TriangleStripMesh::setVertexes(const java::ArrayList<Vertex>& v) { vertexes = v; }
void TriangleStripMesh::setStrips(const java::ArrayList< java::ArrayList<int> >& indexes) { strips = indexes; }
java::ArrayList< java::ArrayList<int> >& TriangleStripMesh::getStrips() { return strips; }

static bool intersectTriangle(const Ray& ray, const Vector3Dd& v0, const Vector3Dd& v1, const Vector3Dd& v2, double& t)
{
    Vector3Dd e1 = v1.subtract(v0);
    Vector3Dd e2 = v2.subtract(v0);
    Vector3Dd h = ray.getDirection().crossProduct(e2);
    double a = e1.dotProduct(h);
    if (std::abs(a) < VSDK::EPSILON) return false;
    double f = 1.0 / a;
    Vector3Dd s = ray.getOrigin().subtract(v0);
    double u = f * s.dotProduct(h);
    if (u < 0.0 || u > 1.0) return false;
    Vector3Dd q = s.crossProduct(e1);
    double v = f * ray.getDirection().dotProduct(q);
    if (v < 0.0 || u + v > 1.0) return false;
    double tt = f * e2.dotProduct(q);
    if (tt > VSDK::EPSILON) { t = tt; return true; }
    return false;
}

Ray* TriangleStripMesh::doIntersectionFirstHit(const Ray& inOut_Ray) const
{
    RayHit hit;
    if (doIntersectionFirstHit(inOut_Ray, &hit) && hit.getRay() != nullptr) {
        return new Ray(*hit.getRay());
    }
    return nullptr;
}

bool TriangleStripMesh::doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const
{
    bool found = false;
    double bestT = 1e308;
    Vector3Dd bestN;

    for (long int s = 0; s < strips.size(); s++) {
        const java::ArrayList<int>& strip = strips.get(s);
        if (strip.size() < 3) continue;
        for (long int i = 2; i < strip.size(); i++) {
            int i0 = strip.get(i-2), i1 = strip.get(i-1), i2 = strip.get(i);
            if (i % 2 == 0) { int tmp = i1; i1 = i2; i2 = tmp; }
            if (i0 < 0 || i1 < 0 || i2 < 0 ||
                i0 >= (int)vertexes.size() || i1 >= (int)vertexes.size() || i2 >= (int)vertexes.size()) continue;

            const Vector3Dd& v0 = vertexes.get(i0).getPosition();
            const Vector3Dd& v1 = vertexes.get(i1).getPosition();
            const Vector3Dd& v2 = vertexes.get(i2).getPosition();

            double t;
            if (intersectTriangle(inRay, v0, v1, v2, t) && t < bestT) {
                bestT = t;
                bestN = v1.subtract(v0).crossProduct(v2.subtract(v0)).normalized();
                found = true;
            }
        }
    }

    if (!found) return false;
    if (outHit != nullptr) {
        if (outHit->shouldStoreRay() || outHit->needsAnySurfaceData()) outHit->setRay(inRay.withT(bestT));
        else outHit->setHitDistance(bestT);
        if (outHit->needsPoint()) outHit->point = inRay.getOrigin().add(inRay.getDirection().multiply(bestT));
        if (outHit->needsNormal()) outHit->normal = bestN;
    }
    return true;
}

void TriangleStripMesh::doExtraInformation(const Ray& inRay, double inT, RayHit* outData) const
{
    if (outData == nullptr) return;
    outData->point = inRay.getOrigin().add(inRay.getDirection().multiply(inT));
}

TriangleMesh* TriangleStripMesh::exportToTriangleMesh()
{
    // Java null arrays are the empty lists of the C++ port
    if ( vertexes.isEmpty() || strips.isEmpty() ) {
        return nullptr;
    }
    TriangleMesh* mesh = new TriangleMesh();
    int count = 0;
    int i;
    int j;

    for ( i = 0; i < strips.size(); i++ ) {
        if ( strips.get(i).size() > 2 ) {
            count += (int)strips.get(i).size() - 2;
        }
    }
    mesh->initVertexPositionsArray((int)vertexes.size());
    java::ArrayList<double>& positions = mesh->getVertexPositions();
    for ( i = 0; i < vertexes.size(); i++ ) {
        positions.get(3*i) = vertexes.get(i).position.x();
        positions.get(3*i+1) = vertexes.get(i).position.y();
        positions.get(3*i+2) = vertexes.get(i).position.z();
    }
    java::ArrayList<int> all;
    for ( i = 0; i < 3*count; i++ ) {
        all.add(0);
    }
    count = 0;
    for ( i = 0; i < strips.size(); i++ ) {
        const java::ArrayList<int>& strip = strips.get(i);
        for ( j = 2; j < strip.size(); j++ ) {
            int p0 = (j % 2 == 0) ? strip.get(j-2) : strip.get(j-1);
            int p1 = (j % 2 == 0) ? strip.get(j-1) : strip.get(j-2);
            int p2 = strip.get(j);
            if ( p0 == p1 || p1 == p2 || p0 == p2 ) {
                continue;
            }
            all.get(3*count) = p0;
            all.get(3*count+1) = p1;
            all.get(3*count+2) = p2;
            count++;
        }
    }
    mesh->initTriangleArrays(count);
    java::ArrayList<int>& indexes = mesh->getTriangleIndexes();
    for ( i = 0; i < 3*count; i++ ) {
        indexes.get(i) = all.get(i);
    }
    return mesh;
}
