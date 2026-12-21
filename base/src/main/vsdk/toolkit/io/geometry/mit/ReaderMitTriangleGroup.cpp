#include <cstdlib>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitTriangleGroup.h"

ReaderMitTriangleGroup::ReaderMitTriangleGroup() {}
ReaderMitTriangleGroup::~ReaderMitTriangleGroup() {}
void ReaderMitTriangleGroup::reset() { vertices.clear(); triangles.clear(); }
bool ReaderMitTriangleGroup::addVertex(const Vector3Dd& vertex) { return vertices.add(vertex); }

bool ReaderMitTriangleGroup::addFace(const char* coordinates)
{
    java::ArrayList<int> indices;
    const char* cursor = coordinates;
    while (*cursor != '\0') {
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n') ++cursor;
        if (*cursor == '\0') break;
        char* end = nullptr;
        const long value = strtol(cursor, &end, 10);
        if (end == cursor || value < 0 || value >= vertices.size()) return false;
        if (!indices.add((int)value)) return false;
        cursor = end;
    }
    if (indices.size() < 3) return false;
    for (long int i = 2; i < indices.size(); ++i) {
        const int a = indices.get(0), b = indices.get(i-1), c = indices.get(i);
        if (a == b || b == c || a == c) continue;
        if (!triangles.add(Triangle(a,b,c))) return false;
    }
    return true;
}

SimpleBody* ReaderMitTriangleGroup::flush(SimpleScene* scene, const SimpleMaterial* material)
{
    if (triangles.isEmpty()) return nullptr;
    TriangleMesh* mesh = new TriangleMesh();
    mesh->initVertexPositionsArray((int)vertices.size());
    java::ArrayList<double>& positions = mesh->getVertexPositions();
    for (long int i = 0; i < vertices.size(); ++i) {
        positions.get(i*3) = vertices.get(i).x();
        positions.get(i*3+1) = vertices.get(i).y();
        positions.get(i*3+2) = vertices.get(i).z();
    }
    mesh->setTriangles(triangles);
    // Prepare shared read-only normals before parallel ray tracing starts.
    mesh->calculateNormals();
    SimpleBody* body = new SimpleBody();
    body->setGeometry(mesh);
    body->setMaterial(new SimpleMaterial(*material));
    scene->addBody(body);
    triangles.clear();
    return body;
}
