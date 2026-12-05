#ifndef __WRITER_GTS__
#define __WRITER_GTS__

#include "java/io/OutputStream.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"

class SimpleScene;
class TriangleMesh;

/**
Writes the triangle meshes of a scene (including the internal meshes of
functional explicit surfaces) to a GTS stream.
*/
class WriterGts : public FilePersistenceElement {
public:
    static void exportEnvironment(java::OutputStream& outputStream,
                                  SimpleScene* scene);
};

#endif
