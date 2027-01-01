#ifndef __POV_RAY_RENDER_STATISTICS__
#define __POV_RAY_RENDER_STATISTICS__

#include "vsdk/toolkit/mathCore/statistics/SolidTextureStatistics.h"
#include "vsdk/toolkit/mathCore/statistics/GeometryStatistics.h"
#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"

/**
Counters of one render task (or, once reduced, of the whole render). The
rays go to VITRAL's `RenderRayStatistics`, with POV-Ray's units: a ray is one
`RenderEngine::trace` call (camera and secondary rays), a shadow ray is one
test of a shadow ray against one shadow casting object ("Shadow Ray Tests"),
transmitted rays cross a surface without refraction and refracted rays are
bent by an index of refraction.
*/
class PovRayRenderStatistics {
  private:
    SolidTextureStatistics solidTextureStatistics;
    GeometryStatistics geometryStatistics;
    RenderRayStatistics rayStatistics;

    long numberOfPixels;
    long numberOfPixelsSuperSampled;
    double usedTime;

  public:
    PovRayRenderStatistics() { reset(); }
    PovRayRenderStatistics(java::ArrayList<PovRayRenderStatistics*> *partsPerThread);

    SolidTextureStatistics *getSolidTextureStatistics();
    const SolidTextureStatistics *getSolidTextureStatistics() const;
    GeometryStatistics *getGeometryStatistics();
    const GeometryStatistics *getGeometryStatistics() const;
    RenderRayStatistics *getRayStatistics();
    const RenderRayStatistics *getRayStatistics() const;

    long getNumberOfPixels() const;
    void incrementNumberOfPixels();
    long getNumberOfPixelsSuperSampled() const;
    void incrementNumberOfPixelsSuperSampled();
    double getUsedTime() const;
    void reset();
};

inline const SolidTextureStatistics *PovRayRenderStatistics::getSolidTextureStatistics() const { return &solidTextureStatistics; }
inline double PovRayRenderStatistics::getUsedTime() const { return usedTime; }
inline GeometryStatistics *PovRayRenderStatistics::getGeometryStatistics() { return &geometryStatistics; }
inline const GeometryStatistics *PovRayRenderStatistics::getGeometryStatistics() const { return &geometryStatistics; }
inline RenderRayStatistics *PovRayRenderStatistics::getRayStatistics() { return &rayStatistics; }
inline const RenderRayStatistics *PovRayRenderStatistics::getRayStatistics() const { return &rayStatistics; }

inline long PovRayRenderStatistics::getNumberOfPixels() const { return numberOfPixels; }
inline void PovRayRenderStatistics::incrementNumberOfPixels() { ++numberOfPixels; }
inline long PovRayRenderStatistics::getNumberOfPixelsSuperSampled() const { return numberOfPixelsSuperSampled; }
inline void PovRayRenderStatistics::incrementNumberOfPixelsSuperSampled() { ++numberOfPixelsSuperSampled; }

#endif
