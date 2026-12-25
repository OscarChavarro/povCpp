#include "environment/intersection/ray/IntersectionTolerances.h"
#include "render/PovRayRendererConfiguration.h"
#include "render/bakedScene/BakedTrace.h"
#include "render/shaders/PovRayRenderStatistics.h"
#include "render/shaders/ShadowRayTest.h"
#include "render/shaders/ShadowShader.h"
#include "java/util/ArrayList.txx"
#include "java/util/PriorityQueue.txx"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.txx"
#include "environment/intersection/ray/PriorityQueuePool.txx"

static constexpr double SHADOW_TOLERANCE = 0.05;

ShadowRayTest::ShadowRayTest(
    const BakedScene &bakedScene,
    RayWithTracingState *lightSourceRay,
    java::PriorityQueue<IntersectionCandidate> *depthQueue,
    double lightSourceDepth,
    ColorRgba *lightColor,
    const TraceService *traceService) :
    bakedScene(bakedScene),
    lightSourceRay(lightSourceRay),
    reciprocals(lightSourceRay->getDirection()),
    depthQueue(depthQueue),
    lightSourceDepth(lightSourceDepth),
    lightColor(lightColor),
    traceService(traceService)
{
}

bool
ShadowRayTest::canUseCsgFirstHit(int objectIndex) const
{
    const TraceableObject *object = bakedScene.traceableObjects.get(objectIndex);
    return object->getKind() != BakedScene::TraceKind::RayCastingComposite && object->getCsgProgramIndex() >= 0;
}

template <DirectSurfaceRecord::Type TYPE>
inline bool
ShadowRayTest::blocksLight(int primitive)
{
    const int objectIndex = bakedScene.getObjectIndex(primitive);
    RaySharedCache &cache = traceService->getRaySharedCache();
    const DirectSurfaceRecord &surface = bakedScene.primitiveSurfaces.get(primitive);
    if (TYPE != DirectSurfaceRecord::Type::None) {
        // Most rays leave here, without a candidate in the queue
        DirectSurfaceRecord::Crossings crossings;
        surface.allCrossingsOf<TYPE>(lightSourceRay, crossings);
        bool between = false;
        for (int i = 0; i < crossings.count; i++) {
            const double t = crossings.t[i];
            between = between || !(t >= lightSourceDepth - IntersectionTolerances::SMALL_TOLERANCE ||
                t <= SHADOW_TOLERANCE);
        }
        if (!between || surface.getNoShadowFlag()) {
            return false;
        }
        if (!static_cast<const PovRayRendererConfiguration *>(
                lightSourceRay->getConfig())->withFilteredShadows()) {
            return true;
        }
    }
    if (!static_cast<const PovRayRendererConfiguration *>(
            lightSourceRay->getConfig())->withFilteredShadows() &&
        canUseCsgFirstHit(objectIndex)) {
        IntersectionCandidate firstHit;
        if (!BakedTrace::traceFirstHit(
                bakedScene, objectIndex, lightSourceRay, firstHit, cache)) {
            return false;
        }

        const double t = firstHit.getIntersection().getT();
        if (t > SHADOW_TOLERANCE &&
            t < lightSourceDepth - IntersectionTolerances::SMALL_TOLERANCE &&
            !firstHit.getAttributes().getNoShadowFlag()) {
            return true;
        }
    }

    BakedTrace::traceAllCrossings(
        bakedScene, objectIndex, lightSourceRay, depthQueue, cache);

    while (depthQueue->size() > 0) {
        IntersectionCandidate localIntersection = depthQueue->poll();
        const double t = localIntersection.getIntersection().getT();
        if (t >= lightSourceDepth - IntersectionTolerances::SMALL_TOLERANCE ||
            t <= SHADOW_TOLERANCE) {
            continue;
        }

        if (localIntersection.getAttributes().getNoShadowFlag()) {
            continue;
        }

        if (!static_cast<const PovRayRendererConfiguration *>(
                lightSourceRay->getConfig())->withFilteredShadows()) {
            depthQueue->clear();
            return true;
        }

        if (ShadowShader::shade(&localIntersection, lightColor,
                depthQueue, traceService)) {
            return true;
        }
    }
    return false;
}

template <DirectSurfaceRecord::Type TYPE>
inline bool
ShadowRayTest::testPrimitive(int primitive, double maximumT, double *hitT)
{
    const TraceableObject *entry = bakedScene.traceableObjects.get(bakedScene.getObjectIndex(primitive));
    if (!entry->getCastsShadow()) {
        return false;
    }
    if (bakedScene.preparedScene->isBounded(primitive) &&
        !AxisAlignedBoundingBox::intersectsRayBefore(
            bakedScene.preparedScene->getBounds(primitive),
            lightSourceRay->getOrigin(), reciprocals,
            lightSourceDepth - IntersectionTolerances::SMALL_TOLERANCE)) {
        return false;
    }

    traceService->getStatistics()->getRayStatistics()->recordShadowRay();
    if (!blocksLight<TYPE>(primitive)) {
        return false;
    }
    // Only whether something blocks the light matters, not where
    *hitT = maximumT;
    return true;
}

bool
ShadowRayTest::testRange(int first, int count, double /*minimumT*/, double &inOutBestT, bool anyHit, int &position)
{
    return SurfaceRuns::testRange(bakedScene, *this, first, count, inOutBestT, anyHit, position);
}
