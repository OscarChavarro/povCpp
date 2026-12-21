#ifndef __READER_OBJ__
#define __READER_OBJ__

#include "java/io/File.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
class SimpleScene;

/**
Reader of Alias/Wavefront OBJ files: positions (`v`), normals (`vn`),
texture coordinates (`vt`) and polygons (`f`), cut in fans of triangles, of
objects (`o` or `g`), with the materials of their libraries (`mtllib` and
`usemtl`) and their textures (`usemap`).

The scene gets one body with a group of a triangle mesh for each object with
triangles. The libraries and the textures are files beside the OBJ file.
Positions, normals and texture coordinates are shared by all the objects, and
a face corner gives their indexes as `v`, `v/vt`, `v/vt/vn` or `v//vn`. Other
lines are not used.
*/
class ReaderObj : public FilePersistenceElement {
public:
    /**
    Adds to the scene a body with the meshes of the file.
    @throws java::IOException when the file cannot be read, or a line has
    fewer numbers than its keyword needs or a malformed number
    */
    static void importEnvironment(const java::File& sceneFile, SimpleScene* scene);
};

#endif
