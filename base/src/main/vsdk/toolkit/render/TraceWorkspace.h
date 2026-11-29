#ifndef __TRACE_WORKSPACE__
#define __TRACE_WORKSPACE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
class TraceWorkspace {
public:
    static const int DEFAULT_MAX_RECURSION_LEVEL = 8;

    RayHit traversalCandidateHit;
    RayHit nearestHit;
    RayHit shadowCandidateHitObj;
    java::ArrayList<RayHit> reflectionHits;
    java::ArrayList<RayHit> shadingHits;
    java::ArrayList<ColorRgb> reflectionColors;
    /** Indices of refraction of the transmissive solids that contain the
    current ray, innermost last; empty means the ray travels in vacuum. */
    java::ArrayList<double> mediumIndices;
    /** Scratch of the ray queries (traversal stacks) */
    RayQueryWorkspace rayQuery;

    TraceWorkspace();
    explicit TraceWorkspace(int maxRecursionLevel);

    RayHit* shadowCandidateHit();
};

#endif
