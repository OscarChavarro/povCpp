#ifndef __SHADOW_RAY_TEST__
#define __SHADOW_RAY_TEST__

#include "render/bakedScene/BakedScene.h"
#include "render/shaders/TraceService.h"
#include "render/bakedScene/SurfaceRuns.h"

// Exact test of the any-hit query over BakedScene::preparedScene for one
// shadow ray. An object is accepted, and the query ends, when it blocks the
// light; with filtered shadows an object that lets light through only filters
// lightColor and the query goes on. Objects that cast no shadow are rejected
// before anything else.
class ShadowRayTest final {
  public:
    ShadowRayTest(
        const BakedScene &bakedScene,
        RayWithTracingState *lightSourceRay,
        java::PriorityQueue<IntersectionCandidate> *depthQueue,
        double lightSourceDepth,
        ColorRgba *lightColor,
        const TraceService *traceService);

    // See SceneRayQuery::closestHitInRanges
    bool testRange(int first, int count, double minimumT, double &inOutBestT, bool anyHit, int &position);
    template <DirectSurfaceRecord::Type TYPE>
    bool testPrimitive(int primitive, double maximumT, double *hitT);

  private:
    const BakedScene &bakedScene;
    RayWithTracingState *lightSourceRay;
    const RaySlabReciprocals reciprocals;
    java::PriorityQueue<IntersectionCandidate> *depthQueue;
    double lightSourceDepth;
    ColorRgba *lightColor;
    const TraceService *traceService;

    bool canUseCsgFirstHit(int objectIndex) const;
    template <DirectSurfaceRecord::Type TYPE>
    bool blocksLight(int primitive);
};

#endif
