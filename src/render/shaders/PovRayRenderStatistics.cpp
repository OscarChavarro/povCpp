#include "render/shaders/PovRayRenderStatistics.h"
#include "java/util/ArrayList.txx"

// Supports multi-thread ray tracing. PovRayRenderStatistics must be totaled after all
// worker threads have been joined.
PovRayRenderStatistics::PovRayRenderStatistics(java::ArrayList<PovRayRenderStatistics*> *partsPerThread)
{
    reset();

    if (partsPerThread == nullptr) {
        return;
    }

    // Collected alongside the scalar counters below and reduced through
    // SolidTextureStatistics's / GeometryStatistics's own parts-summing
    // constructors, rather than summing their fields inline here, so each
    // reduction lives in one place and stays in sync however many fields it
    // grows to.
    java::ArrayList<SolidTextureStatistics*> solidTextureStatisticsParts;
    java::ArrayList<GeometryStatistics*> geometryStatisticsParts;

    for (long i = 0; i < partsPerThread->size(); ++i) {
        const PovRayRenderStatistics *part = partsPerThread->get(i);
        if (part == nullptr) {
            continue;
        }

        solidTextureStatisticsParts.add(
            const_cast<SolidTextureStatistics*>(&part->solidTextureStatistics));
        geometryStatisticsParts.add(
            const_cast<GeometryStatistics*>(&part->geometryStatistics));

        rayStatistics.add(part->rayStatistics);
        numberOfPixels += part->numberOfPixels;
        numberOfPixelsSuperSampled += part->numberOfPixelsSuperSampled;
        usedTime += part->usedTime;
    }

    solidTextureStatistics = SolidTextureStatistics(&solidTextureStatisticsParts);
    geometryStatistics = GeometryStatistics(&geometryStatisticsParts);
}

SolidTextureStatistics*
PovRayRenderStatistics::getSolidTextureStatistics()
{
    return &solidTextureStatistics;
}

void
PovRayRenderStatistics::reset()
{
    numberOfPixels = 0L;
    numberOfPixelsSuperSampled = 0L;
    geometryStatistics.reset();
    solidTextureStatistics.reset();
    rayStatistics.clear();
    usedTime = 0.0;
}
