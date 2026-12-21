#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/WriterCommon.h"
#include "vsdk/toolkit/io/geometry/obj/WriterObj.h"

namespace {

void line(java::OutputStream& os, const java::String& text)
{
    FilePersistenceElement::writeAsciiLine(os, text.c_str());
}

java::String d(double value)
{
    return java::Double::toString(value);
}

/**
The coordinates of the i-th vector of the array, rotated to Y up (0 - y
writes a 0 as 0.0, not -0.0).
*/
java::String yUp(const java::ArrayList<double>& vectors, int i)
{
    return d(vectors.get(3*i)) + " " + d(vectors.get(3*i+2)) + " " +
        d(0.0 - vectors.get(3*i+1));
}

/**
A corner of a face: the number of its vertex, followed by the same number
for its texture coordinates (`n/n`), its normal (`n//n`) or both (`n/n/n`),
as the mesh has them.
*/
java::String corner(long number, bool withUvs, bool withNormals)
{
    java::String n = java::String::valueOf(number);
    if ( withNormals ) {
        return n + "/" + (withUvs ? n : java::String("")) + "/" + n;
    }
    return withUvs ? n + "/" + n : n;
}

/**
Writes the vertices of the mesh and its object, whose vertex numbers start
after `verticesBefore`.
*/
void exportMesh(java::OutputStream& out, TriangleMesh* mesh,
                long verticesBefore)
{
    int numVertices = mesh->getNumVertices();
    int numTriangles = mesh->getNumTriangles();
    java::ArrayList<double>& positions = mesh->getVertexPositions();
    java::ArrayList<double>& normals = mesh->getVertexNormals();
    java::ArrayList<double>& uvs = mesh->getVertexUvs();
    java::ArrayList<int>& triangles = mesh->getTriangleIndexes();
    // As Java's null arrays
    bool withNormals = normals.size() > 0;
    bool withUvs = uvs.size() > 0;
    int i;

    line(out, java::String("# ") + java::String::valueOf(numVertices) +
         " vertex positions");
    for ( i = 0; i < numVertices; i++ ) {
        line(out, java::String("v ") + yUp(positions, i));
    }

    line(out, java::String("# ") + java::String::valueOf(numVertices) +
         " vertex texture coordinates");
    for ( i = 0; i < numVertices && withUvs; i++ ) {
        line(out, java::String("vt ") + d(uvs.get(2*i)) + " " +
             d(uvs.get(2*i+1)));
    }

    line(out, java::String("# ") + java::String::valueOf(numVertices) +
         " vertex normals");
    for ( i = 0; i < numVertices && withNormals; i++ ) {
        line(out, java::String("vn ") + yUp(normals, i));
    }

    line(out, java::String("# ") + java::String::valueOf(numTriangles) +
         " triangles");
    line(out, "o NewObject");
    for ( i = 0; i < numTriangles; i++ ) {
        line(out, java::String("f ") +
             corner(triangles.get(3*i) + verticesBefore + 1, withUvs,
                    withNormals) + " " +
             corner(triangles.get(3*i+1) + verticesBefore + 1, withUvs,
                    withNormals) + " " +
             corner(triangles.get(3*i+2) + verticesBefore + 1, withUvs,
                    withNormals));
    }
}

}

void WriterObj::exportEnvironment(java::OutputStream& outputStream,
                                  SimpleScene* scene)
{
    line(outputStream, "# OBJ File generated with VitralSDK.");
    line(outputStream, "# http://sophia.javeriana.edu.co/~ochavarr");

    java::ArrayList<SimpleBody*>& bodies = scene->getSimpleBodies();
    long verticesBefore = 0;
    for ( long int i = 0; i < bodies.size(); i++ ) {
        TriangleMesh* mesh = writerMeshOf(bodies.get(i)->getGeometry());
        if ( mesh != nullptr ) {
            exportMesh(outputStream, mesh, verticesBefore);
            verticesBefore += mesh->getNumVertices();
        }
    }
}
