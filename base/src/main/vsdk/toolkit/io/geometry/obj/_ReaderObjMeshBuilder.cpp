#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjMeshBuilder.h"

static java::ArrayList<int> pair(int first, int second)
{
    java::ArrayList<int> pair;
    pair.add(first);
    pair.add(second);
    return pair;
}

_ReaderObjMeshBuilder::_ReaderObjMeshBuilder(const java::String& name) : name(name)
{
    textureSelections.add(1);
}

java::String _ReaderObjMeshBuilder::getName() const
{
    return name;
}

void _ReaderObjMeshBuilder::setName(const java::String& newName)
{
    name = newName;
}

int _ReaderObjMeshBuilder::numTriangles() const
{
    return (int)(corners.size() / 3);
}

void _ReaderObjMeshBuilder::addPolygon(const java::ArrayList<_ReaderObjVertex>& polygon)
{
    for ( long int i = 2; i < polygon.size(); i++ ) {
        corners.add(polygon.get(0));
        corners.add(polygon.get(i - 1));
        corners.add(polygon.get(i));
    }
}

void _ReaderObjMeshBuilder::useMaterial(const SimpleMaterial* material)
{
    materials.add(material == 0 ? 0 : new SimpleMaterial(*material));
    materialSelections.add(pair(numTriangles(), (int)materials.size() - 1));
}

void _ReaderObjMeshBuilder::useFirstMaterialOf(const _ReaderObjMaterialLibrary& library)
{
    if ( materials.size() == 0 && !library.isEmpty() ) {
        materials.add(new SimpleMaterial(library.first()));
        materialSelections.add(pair(0, 0));
    }
}

void _ReaderObjMeshBuilder::useTexture(Image* texture)
{
    int index = 0;
    if ( texture != 0 ) {
        index = (int)textures.indexOf(texture) + 1;
        if ( index == 0 ) {
            textures.add(texture);
            textureSelections.add(0);
            index = (int)textures.size();
        }
    }
    textureSelections.set(index, textureSelections.get(index) + 1);
}

/**
The vertex of a corner; a position out of the file is its first one, and a
missing normal or texture coordinate is 0.
*/
static Vertex vertex(const _ReaderObjVertex& corner, const java::ArrayList<Vector3Dd>& positions,
                     const java::ArrayList<Vector3Dd>& normals,
                     const java::ArrayList<Vector3Dd>& textureCoordinates)
{
    static const Matrix4x4d yUpToZUp =
        Matrix4x4d().axisRotation(java::Math::toRadians(90), Vector3Dd(1, 0, 0));
    int position = _ReaderObjVertex::resolve(corner.position, (int)positions.size());
    Vertex result(yUpToZUp.multiply(positions.get(position < 0 ? 0 : position)));
    int normal = _ReaderObjVertex::resolve(corner.normal, (int)normals.size());
    result.setNormal(normal < 0 ? Vector3Dd(0, 0, 0) : yUpToZUp.multiply(normals.get(normal)));
    int uv = _ReaderObjVertex::resolve(corner.textureCoordinate, (int)textureCoordinates.size());
    if ( uv >= 0 ) {
        result.u = textureCoordinates.get(uv).x();
        result.v = textureCoordinates.get(uv).y();
    }
    return result;
}

TriangleMesh _ReaderObjMeshBuilder::build(const java::ArrayList<Vector3Dd>& positions,
                                          const java::ArrayList<Vector3Dd>& normals,
                                          const java::ArrayList<Vector3Dd>& textureCoordinates)
{
    java::HashMap<java::String, int> vertexIndexes;
    java::ArrayList<Vertex> vertexes;
    java::ArrayList<int> points;
    for ( long int i = 0; i < corners.size(); i++ ) {
        java::String key = corners.get(i).key();
        const int* index = vertexIndexes.get(key);
        if ( index != 0 ) {
            points.add(*index);
            continue;
        }
        vertexIndexes.put(key, (int)vertexes.size());
        points.add((int)vertexes.size());
        vertexes.add(vertex(corners.get(i), positions, normals, textureCoordinates));
    }
    java::ArrayList<Triangle> triangles;
    for ( long int i = 0; i + 2 < points.size(); i += 3 ) {
        triangles.add(Triangle(points.get(i), points.get(i + 1), points.get(i + 2)));
    }

    TriangleMesh mesh;
    mesh.setName(name);
    mesh.setVertexes(vertexes, true, false, false, true);
    mesh.setTriangles(triangles);
    if ( materials.size() == 0 ) {
        materials.add(new SimpleMaterial(
            SimpleMaterial().withName("default obj material").withDoubleSided(false)));
    }
    for ( long int i = 0; i < materials.size(); i++ ) {
        if ( materials.get(i) == 0 ) {
            materials.set(i, new SimpleMaterial(SimpleMaterial().withDoubleSided(false)));
        }
    }
    mesh.setMaterials(materials);
    mesh.setMaterialRanges(materialRanges());
    mesh.setTextures(textures);
    mesh.setTextureRanges(textureRanges());
    return mesh;
}

java::ArrayList< java::ArrayList<int> > _ReaderObjMeshBuilder::materialRanges() const
{
    java::ArrayList< java::ArrayList<int> > selections = materialSelections;
    selections.add(pair(numTriangles(), (int)materials.size() - 1));
    java::ArrayList< java::ArrayList<int> > ranges;
    ranges.add(pair(0, 0));
    for ( long int i = 1; i < selections.size(); i++ ) {
        ranges.add(pair(selections.get(i).get(0), selections.get(i - 1).get(1)));
    }
    return ranges;
}

java::ArrayList< java::ArrayList<int> > _ReaderObjMeshBuilder::textureRanges() const
{
    java::ArrayList< java::ArrayList<int> > ranges;
    for ( long int texture = 0; texture < textureSelections.size(); texture++ ) {
        for ( int i = 0; i < textureSelections.get(texture); i++ ) {
            ranges.add(pair(0, (int)texture));
        }
    }
    return ranges;
}
