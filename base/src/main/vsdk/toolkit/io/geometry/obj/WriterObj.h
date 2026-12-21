#ifndef __WRITER_OBJ__
#define __WRITER_OBJ__

#include "java/io/OutputStream.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"

class SimpleScene;
class TriangleMesh;

/**
Writer of the triangle meshes of a scene as a Wavefront OBJ file: an object
(`o NewObject`) for each body whose geometry is a TriangleMesh or a
FunctionalExplicitSurface (its internal mesh), in the coordinates of the
geometry (the placement of the bodies is not written). Other geometries are
skipped.

OBJ files are Y up, so the positions and the normals are rotated -90 degrees
about X, the inverse of what ReaderObj does: (x, y, z) is written as
(x, z, -y), exactly. The file has a single list of vertices, so the vertex
numbers of the faces of an object continue from the vertices of the objects
before it. A corner of a face refers to the texture coordinates and the
normal of the same number as its vertex, when the mesh has them.
*/
class WriterObj : public FilePersistenceElement {
public:
    static void exportEnvironment(java::OutputStream& outputStream,
                                  SimpleScene* scene);
};

#endif
