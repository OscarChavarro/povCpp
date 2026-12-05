#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"
#include "vsdk/toolkit/render/Md2FrameBuilder.h"

const double Md2ViewerSelectionGeometry::MIN_NORMAL_LENGTH = 1.0e-9;

Md2ViewerSelectionGeometry::CommandList::CommandList(bool strip, int index)
    : strip(strip), index(index)
{
}

bool Md2ViewerSelectionGeometry::CommandList::isStrip() const
{
    return strip;
}

int Md2ViewerSelectionGeometry::CommandList::getIndex() const
{
    return index;
}

Md2ViewerSelectionGeometry::Pose::Pose(const java::ArrayList<float>& from,
    const java::ArrayList<float>& to,
    const java::ArrayList<short>& fromNormals,
    const java::ArrayList<short>& toNormals, float fraction)
    : from(from), to(to), fromNormals(fromNormals), toNormals(toNormals),
      fraction(fraction)
{
}

float Md2ViewerSelectionGeometry::Pose::lerp(float a, float b) const
{
    return a + fraction * (b - a);
}

Vector3Dd Md2ViewerSelectionGeometry::Pose::position(int vertex) const
{
    return Vector3Dd(
        lerp(from.get(3 * vertex), to.get(3 * vertex)),
        lerp(from.get(3 * vertex + 1), to.get(3 * vertex + 1)),
        lerp(from.get(3 * vertex + 2), to.get(3 * vertex + 2)));
}

Vector3Dd Md2ViewerSelectionGeometry::Pose::normal(int vertex) const
{
    const float* a = Md2Mesh::anorms[fromNormals.get(vertex)];
    const float* b = Md2Mesh::anorms[toNormals.get(vertex)];
    return Vector3Dd(lerp(a[0], b[0]), lerp(a[1], b[1]), lerp(a[2], b[2]));
}

Md2ViewerSelectionGeometry::Md2ViewerSelectionGeometry(
    const java::ArrayList<float>& triangles,
    const java::ArrayList<float>& edges,
    const java::ArrayList<Md2ViewerCornerLabel>& corners,
    const java::String& description, const Vector3Dd& center,
    const Vector3Dd* normal)
    : triangles(triangles), edges(edges), corners(corners),
      description(description), center(center),
      normal(normal != nullptr ? *normal : Vector3Dd()),
      hasNormal(normal != nullptr)
{
}

const java::ArrayList<float>& Md2ViewerSelectionGeometry::getTriangles() const
{
    return triangles;
}

const java::ArrayList<float>& Md2ViewerSelectionGeometry::getEdges() const
{
    return edges;
}

const java::ArrayList<Md2ViewerCornerLabel>&
Md2ViewerSelectionGeometry::getCorners() const
{
    return corners;
}

const java::String& Md2ViewerSelectionGeometry::getDescription() const
{
    return description;
}

const Vector3Dd& Md2ViewerSelectionGeometry::getCenter() const
{
    return center;
}

const Vector3Dd* Md2ViewerSelectionGeometry::getNormal() const
{
    return hasNormal ? &normal : nullptr;
}

Md2ViewerSelectionGeometry* Md2ViewerSelectionGeometry::build(Md2Mesh* mesh,
    const Md2ViewerSelection& selection)
{
    if ( mesh->frameVertices.isEmpty() ||
         mesh->frameNormalIndices.isEmpty() ) {
        return nullptr;
    }
    Pose* current = pose(mesh);
    Md2ViewerSelectionGeometry* geometry =
        selection.getKind() == Md2ViewerSelectionKind::TRIANGLE ?
        triangle(mesh, selection, *current) :
        command(mesh, selection, *current);
    delete current;
    return geometry;
}

Md2ViewerSelectionGeometry::CommandList
Md2ViewerSelectionGeometry::commandList(const Md2Mesh* mesh, int command)
{
    bool strip = mesh->glCmdIsStrip.get(command);
    int index = 0;
    for ( int i = 0; i < command; i++ ) {
        if ( mesh->glCmdIsStrip.get(i) == strip ) {
            index++;
        }
    }
    return CommandList(strip, index);
}

Md2ViewerSelectionGeometry::Pose* Md2ViewerSelectionGeometry::pose(
    Md2Mesh* mesh)
{
    float frames[3];
    Md2FrameBuilder::selectFrames(mesh, frames);
    int frame = (int)frames[0];
    int nextFrame = (int)frames[1];
    return new Pose(mesh->frameVertices.get(frame),
        mesh->frameVertices.get(nextFrame),
        mesh->frameNormalIndices.get(frame),
        mesh->frameNormalIndices.get(nextFrame), frames[2]);
}

Md2ViewerSelectionGeometry* Md2ViewerSelectionGeometry::triangle(
    const Md2Mesh* mesh, const Md2ViewerSelection& selection,
    const Pose& pose)
{
    const java::ArrayList<int>& vertices =
        mesh->triangles.get(2 * selection.getIndex());
    const java::ArrayList<int>& texCoords =
        mesh->triangles.get(2 * selection.getIndex() + 1);
    java::ArrayList<Md2ViewerCornerLabel> corners;
    for ( int j = 0; j < (int)vertices.size(); j++ ) {
        corners.add(Md2ViewerCornerLabel(pose.position(vertices.get(j)),
            java::String("v ") + java::String::valueOf(vertices.get(j)) +
            " \xC2\xB7 t " + java::String::valueOf(texCoords.get(j)),
            j == selection.getCorner()));
    }
    java::String description = java::String("triangle ") +
        java::String::valueOf(selection.getIndex()) +
        " \xC2\xB7 vertices " + join(vertices) +
        " \xC2\xB7 texture coordinates " + join(texCoords);
    java::ArrayList< java::ArrayList<int> > triangles;
    triangles.add(vertices);
    return of(pose, triangles, vertices, corners, description);
}

Md2ViewerSelectionGeometry* Md2ViewerSelectionGeometry::command(
    const Md2Mesh* mesh, const Md2ViewerSelection& selection,
    const Pose& pose)
{
    CommandList list = commandList(mesh, selection.getIndex());
    const java::ArrayList<int>& indices = (list.isStrip() ?
        mesh->glCmdVertIndexStrip : mesh->glCmdVertIndexFan)
        .get(list.getIndex());
    java::ArrayList< java::ArrayList<int> > triangles;
    for ( int j = 2; j < (int)indices.size(); j++ ) {
        if ( list.isStrip() ) {
            int a = (j & 1) == 0 ? j - 2 : j - 1;
            int b = (j & 1) == 0 ? j - 1 : j - 2;
            triangles.add(threeOf(indices.get(a), indices.get(b),
                indices.get(j)));
        }
        else {
            triangles.add(threeOf(indices.get(0), indices.get(j - 1),
                indices.get(j)));
        }
    }
    java::ArrayList<Md2ViewerCornerLabel> corners;
    if ( indices.size() <= MAX_COMMAND_LABELS ) {
        for ( int j = 0; j < (int)indices.size(); j++ ) {
            corners.add(Md2ViewerCornerLabel(pose.position(indices.get(j)),
                java::String::valueOf(j) + ": v " +
                java::String::valueOf(indices.get(j)), false));
        }
    }
    java::String description = java::String("glCommand ") +
        java::String::valueOf(selection.getIndex()) + " \xC2\xB7 triangle " +
        (list.isStrip() ? "strip" : "fan") + " of " +
        java::String::valueOf((int)indices.size()) + " vertices";
    return of(pose, triangles, indices, corners, description);
}

/**
@param triangles the vertex indices of each triangle
@param vertices the vertex indices whose mean is the center
*/
Md2ViewerSelectionGeometry* Md2ViewerSelectionGeometry::of(const Pose& pose,
    const java::ArrayList< java::ArrayList<int> >& triangles,
    const java::ArrayList<int>& vertices,
    const java::ArrayList<Md2ViewerCornerLabel>& corners,
    const java::String& description)
{
    java::ArrayList<float> fill;
    java::ArrayList<float> edges;
    for ( long i = 0; i < 9 * triangles.size(); i++ ) {
        fill.add(0.0f);
    }
    for ( long i = 0; i < 18 * triangles.size(); i++ ) {
        edges.add(0.0f);
    }
    Vector3Dd facing;
    for ( long i = 0; i < triangles.size(); i++ ) {
        const java::ArrayList<int>& triangle = triangles.get(i);
        Vector3Dd points[3];
        for ( int j = 0; j < 3; j++ ) {
            points[j] = pose.position(triangle.get(j));
        }
        for ( int j = 0; j < 3; j++ ) {
            const Vector3Dd& p = points[j];
            const Vector3Dd& q = points[(j + 1) % 3];
            put(fill, 9 * i + 3 * j, p);
            put(edges, 18 * i + 6 * j, p);
            put(edges, 18 * i + 6 * j + 3, q);
        }
        facing = facing.add(outerNormal(pose, triangle, points));
    }
    Vector3Dd center;
    for ( long i = 0; i < vertices.size(); i++ ) {
        center = center.add(pose.position(vertices.get(i)));
    }
    if ( vertices.size() > 0 ) {
        center = center.multiply(1.0 / vertices.size());
    }
    Vector3Dd unit = facing.normalized();
    return new Md2ViewerSelectionGeometry(fill, edges, corners, description,
        center, facing.length() > MIN_NORMAL_LENGTH ? &unit : nullptr);
}

/**
The normal of a triangle, as long as twice its area, turned to the side
its vertex normals point to: the winding of the triangles of a model does
not tell which of their sides is the outer one, its vertex normals do.
*/
Vector3Dd Md2ViewerSelectionGeometry::outerNormal(const Pose& pose,
    const java::ArrayList<int>& triangle, const Vector3Dd points[3])
{
    Vector3Dd normal = points[1].subtract(points[0])
        .crossProduct(points[2].subtract(points[0]));
    Vector3Dd outward;
    for ( long i = 0; i < triangle.size(); i++ ) {
        outward = outward.add(pose.normal(triangle.get(i)));
    }
    return normal.dotProduct(outward) < 0 ? normal.multiply(-1) : normal;
}

void Md2ViewerSelectionGeometry::put(java::ArrayList<float>& target,
                                     long offset, const Vector3Dd& p)
{
    target.set(offset, (float)p.x());
    target.set(offset + 1, (float)p.y());
    target.set(offset + 2, (float)p.z());
}

java::String Md2ViewerSelectionGeometry::join(
    const java::ArrayList<int>& values)
{
    java::String text;
    for ( long i = 0; i < values.size(); i++ ) {
        if ( i > 0 ) {
            text += ", ";
        }
        text += java::String::valueOf(values.get(i));
    }
    return text;
}

java::ArrayList<int> Md2ViewerSelectionGeometry::threeOf(int a, int b, int c)
{
    java::ArrayList<int> three;
    three.add(a);
    three.add(b);
    three.add(c);
    return three;
}
