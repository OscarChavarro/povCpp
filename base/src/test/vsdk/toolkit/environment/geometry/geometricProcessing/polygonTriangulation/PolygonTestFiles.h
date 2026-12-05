#ifndef __POLYGON_TEST_FILES__
#define __POLYGON_TEST_FILES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class Polygon2D;

// Example polygons of the repository, in `etc/polygons`.
class PolygonTestFiles {
public:
    // Names without extension. The examples are numbered from 1, without gaps.
    static java::ArrayList<java::String> names();

    // Names of the examples that the monotone decomposition and the ear clipping
    // do not support.
    static java::ArrayList<java::String> monotoneExclusions();

    // Adds the contours of the example to the polygon, which must be new. Returns false
    // if the file can not be read.
    static bool read(const java::String& name, Polygon2D& polygon);
};

#endif
