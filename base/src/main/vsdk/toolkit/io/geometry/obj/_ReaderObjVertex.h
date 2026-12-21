#ifndef __READER_OBJ_VERTEX__
#define __READER_OBJ_VERTEX__

#include "java/lang/String.h"

/**
The indexes of a face corner of an OBJ file, as the file writes them: from
1, or negative to count back from the last element read, or 0 when the
corner does not give the element. Two corners with the same indexes become
one vertex of the mesh.
*/
class _ReaderObjVertex {
  public:
    int position;
    int textureCoordinate;
    int normal;

    // Only used by ArrayList
    _ReaderObjVertex();
    _ReaderObjVertex(int position, int textureCoordinate, int normal);

    /**
    The corner of a face token: `v`, `v/vt`, `v/vt/vn` or `v//vn`. A missing
    or malformed index is 0.
    */
    static _ReaderObjVertex parse(const java::String& token);

    /**
    The place in a list of `count` elements of a file index, or -1 when it is
    0 or out of the list.
    */
    static int resolve(int index, int count);

    /** The key of the corner, for the vertexes that the mesh shares. */
    java::String key() const;
};

#endif
