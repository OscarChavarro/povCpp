#ifndef __POLYGON_TEST_FILES__
#define __POLYGON_TEST_FILES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class Polygon2D;
class TriangulationConstraints;

// Example polygons of the repository, in `etc/polygons`.
class PolygonTestFiles {
public:
    // Names without extension. The examples are numbered from 1, without gaps.
    static java::ArrayList<java::String> names();

    // Names of the examples that the monotone decomposition and the ear clipping
    // do not support.
    static java::ArrayList<java::String> monotoneExclusions();

    // Names of the examples whose constraints the method does not support.
    static java::ArrayList<java::String> constraintExclusions(const java::String& method);

    // Adds the contours of the example to the polygon, which must be new. Returns false
    // if the file can not be read.
    static bool read(const java::String& name, Polygon2D& polygon);

    // The same, and adds the constraints of the example, if it has any, to the
    // constraints, which must be empty.
    static bool read(const java::String& name, Polygon2D& polygon,
        TriangulationConstraints& constraints);
};

#endif
