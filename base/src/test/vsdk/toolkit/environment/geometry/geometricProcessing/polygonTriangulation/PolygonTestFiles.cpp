#include <cstdio>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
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
