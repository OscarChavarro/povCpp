#include <cstdio>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/TriangulationConstraints.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTestFiles.h"

static const char* const POLYGONS_DIRECTORY = VITRAL_REPOSITORY_ROOT "/etc/polygons/";

static FILE* openFile(const java::String& fileName)
{
    return std::fopen(java::String(POLYGONS_DIRECTORY).concat(fileName).c_str(), "r");
}

java::ArrayList<java::String> PolygonTestFiles::names()
{
    java::ArrayList<java::String> names;
    while (true) {
        char name[32];
        std::snprintf(name, sizeof(name), "example%02ld", names.size() + 1);
        FILE* input = openFile(java::String(name).concat(".polygon"));
        if (input == nullptr) {
            return names;
        }
        std::fclose(input);
        names.add(name);
    }
}

// Each line of the file is the name of an example, and the reason.
java::ArrayList<java::String> PolygonTestFiles::monotoneExclusions()
{
    java::ArrayList<java::String> names;
    FILE* input = openFile("monotoneExclusions.txt");
    if (input == nullptr) {
        return names;
    }
    char name[32];
    while (std::fscanf(input, "%31s%*[^\n]", name) == 1) {
        names.add(name);
    }
    std::fclose(input);
    return names;
}

// Each line of the file is the name of an example, the methods separated by commas, and
// the reason.
java::ArrayList<java::String> PolygonTestFiles::constraintExclusions(const java::String& method)
{
    java::ArrayList<java::String> names;
    FILE* input = openFile("constraintExclusions.txt");
    if (input == nullptr) {
        return names;
    }
    char name[32];
    char methods[128];
    while (std::fscanf(input, "%31s %127s%*[^\n]", name, methods) == 2) {
        const java::String list = java::String(",").concat(methods).concat(",");
        if (list.indexOf(java::String(",").concat(method).concat(",")) >= 0) {
            names.add(name);
        }
    }
    std::fclose(input);
    return names;
}

static bool readContours(FILE* input, Polygon2D& polygon)
{
    int contourCount = 0;
    if (std::fscanf(input, "%d", &contourCount) != 1) {
        return false;
    }
    for (int i = 0; i < contourCount; ++i) {
        // A new polygon already has its first loop
        if (i > 0) {
            polygon.nextLoop();
        }
        int vertexCount = 0;
        if (std::fscanf(input, "%d", &vertexCount) != 1) {
            return false;
        }
        for (int j = 0; j < vertexCount; ++j) {
            double x = 0.0;
            double y = 0.0;
            if (std::fscanf(input, "%lf %lf", &x, &y) != 2) {
                return false;
            }
            polygon.addVertex(x, y);
        }
    }
    return true;
}

// Optional sections after the contours: `segments N` with N lines `x0 y0 x1 y1`, and
// `points M` with M lines `x y`.
static bool readConstraints(FILE* input, TriangulationConstraints& constraints)
{
    char section[16];
    int sectionResult = std::fscanf(input, "%15s", section);
    if (sectionResult == 1 && java::String(section).equals("segments")) {
        int count = 0;
        if (std::fscanf(input, "%d", &count) != 1) {
            return false;
        }
        for (int i = 0; i < count; ++i) {
            double x0 = 0.0;
            double y0 = 0.0;
            double x1 = 0.0;
            double y1 = 0.0;
            if (std::fscanf(input, "%lf %lf %lf %lf", &x0, &y0, &x1, &y1) != 4) {
                return false;
            }
            constraints.addSegment(x0, y0, x1, y1);
        }
        sectionResult = std::fscanf(input, "%15s", section);
    }
    if (sectionResult == 1 && java::String(section).equals("points")) {
        int count = 0;
        if (std::fscanf(input, "%d", &count) != 1) {
            return false;
        }
        for (int i = 0; i < count; ++i) {
            double x = 0.0;
            double y = 0.0;
            if (std::fscanf(input, "%lf %lf", &x, &y) != 2) {
                return false;
            }
            constraints.addPoint(x, y);
        }
        sectionResult = std::fscanf(input, "%15s", section);
    }
    return sectionResult != 1;
}

bool PolygonTestFiles::read(const java::String& name, Polygon2D& polygon,
    TriangulationConstraints& constraints)
{
    FILE* input = openFile(java::String(name).concat(".polygon"));
    if (input == nullptr) {
        return false;
    }
    const bool isRead = readContours(input, polygon) && readConstraints(input, constraints);
    std::fclose(input);
    return isRead;
}

bool PolygonTestFiles::read(const java::String& name, Polygon2D& polygon)
{
    FILE* input = openFile(java::String(name).concat(".polygon"));
    if (input == nullptr) {
        return false;
    }
    const bool isRead = readContours(input, polygon);
    std::fclose(input);
    return isRead;
}
