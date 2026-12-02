#include "environment/intersection/ray/IntersectionTolerances.h"
#include "render/shaders/PovRayRenderStatistics.h"
#include "render/PovRayRendererConfiguration.h"
#include "render/shaders/BlinnPhongSpecularShader.h"
#include "render/shaders/DirectLightShader.h"
#include "render/shaders/LambertShader.h"
#include "render/shaders/LightSamplerShader.h"
#include "render/shaders/PhongSpecularShader.h"
#include "render/shaders/ShadowShader.h"
#include "render/bakedScene/BakedTrace.h"
#include "java/util/ArrayList.txx"
#include "java/util/PriorityQueue.txx"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.txx"
#include "environment/intersection/ray/PriorityQueuePool.txx"

static constexpr double SHADOW_TOLERANCE = 0.05;

bool
DirectLightShader::canUseCsgFirstHitForShadow(const BakedScene &bakedScene, int objectIndex)
{
    const TraceableObject *object = bakedScene.traceableObjects.get(objectIndex);
    return object->getKind() != BakedScene::TraceKind::RayCastingComposite && object->getCsgProgramIndex() >= 0;
}

bool
DirectLightShader::traceShadowObject(
    const BakedScene &bakedScene,
    int objectIndex,
    RayWithTracingState *lightSourceRay,
    java::PriorityQueue<IntersectionCandidate> *localDepthQueue,
    double lightSourceDepth,
    ColorRgba *lightColor,
    const TraceService *traceService)
{
    RaySharedCache &cache = traceService->getRaySharedCache();
    if (!static_cast<const PovRayRendererConfiguration *>(
            lightSourceRay->getConfig())->withFilteredShadows() &&
        canUseCsgFirstHitForShadow(bakedScene, objectIndex)) {
        IntersectionCandidate firstHit;
        if (!BakedTrace::traceFirstHit(
                bakedScene, objectIndex, lightSourceRay, firstHit, cache)) {
            return false;
        }

        const double t = firstHit.getIntersection().t;
        if (t > SHADOW_TOLERANCE &&
            t < lightSourceDepth - IntersectionTolerances::SMALL_TOLERANCE &&
            !firstHit.getAttributes().getNoShadowFlag()) {
            return true;
        }
    }

    BakedTrace::traceAllCrossings(
        bakedScene, objectIndex, lightSourceRay, localDepthQueue, cache);

    while (localDepthQueue->size() > 0) {
        IntersectionCandidate localIntersection = localDepthQueue->poll();
        const double t = localIntersection.getIntersection().t;
        if (t >= lightSourceDepth - IntersectionTolerances::SMALL_TOLERANCE ||
            t <= SHADOW_TOLERANCE) {
            continue;
        }

        if (localIntersection.getAttributes().getNoShadowFlag()) {
            continue;
        }

        if (!static_cast<const PovRayRendererConfiguration *>(
                lightSourceRay->getConfig())->withFilteredShadows()) {
            localDepthQueue->clear();
            return true;
        }

        if (ShadowShader::shade(&localIntersection, lightColor,
                localDepthQueue, traceService)) {
            return true;
        }
    }
    return false;
}

void
DirectLightShader::shade(const PovRayMaterial *texture, const Vector3Dd *intersectionPoint,
    const RayWithTracingState *eye, const Vector3Dd *surfaceNormal, const ColorRgba *surfaceColor,
    ColorRgba *color, double attenuation, const TraceService *traceService,
    const java::ArrayList<Light*> &lightSources,
    const BakedScene &bakedScene)
{
    double lightSourceDepth;
    RayWithTracingState lightSourceRay;
    bool intersectionFound;
    Vector3Dd rEye;
    ColorRgba lightColor(0.0, 0.0, 0.0, 0.0);
    java::PriorityQueue<IntersectionCandidate> *localDepthQueue;

    rEye = Vector3Dd(0, 0, 0);

    if ((texture->getObjectDiffuse() == 0.0) && (texture->getObjectSpecular() == 0.0) &&
        (texture->getObjectPhong() == 0.0)) {
        return;
    }

    if (texture->getObjectSpecular() != 0.0) {
        rEye = Vector3Dd(
            -eye->getDirection().x(), -eye->getDirection().y(), -eye->getDirection().z());
    }

    traceService->getRaySharedCache().ensureCapacity(
        (int)bakedScene.statistics->getQuadricViewpointSlotCount(),
        (int)bakedScene.statistics->getPlaneViewpointSlotCount());

    localDepthQueue = eye->getIntersectionQueuePool()->pop();
    lightSourceRay.setShadowRay(true);
    lightSourceRay.setPrimaryRay(false);
    // Shadow rays only ever need doIntersectionForAllRayCrossings()'s hitDistance (ShadowShader
    // never reads a normal); document that explicitly via the mask, mirroring
    // VITRAL's RayHit::DETAIL_NONE for the same case.
    lightSourceRay.setRequiredDetailMask(RayWithTracingState::DETAIL_NONE);
    lightSourceRay.setGeometryStatistics(eye->getGeometryStatistics());
    lightSourceRay.setConfig(eye->getConfig());
    lightSourceRay.setIntersectionQueuePool(eye->getIntersectionQueuePool());

    for (long int _li = 0; _li < lightSources.size(); _li++) {
        const Light *lightSource = lightSources.get(_li);
        intersectionFound = false;

        LightSamplerShader::sample(lightSource, &lightSourceDepth, &lightSourceRay,
            intersectionPoint, &lightColor);

        // What objects does this ray intersect?
        if (static_cast<const PovRayRendererConfiguration *>(eye->getConfig())->withShadows()) {
            PovRayRenderStatistics &stats = *traceService->getStatistics();
            const java::ArrayList<int> &boundedShadowObjects =
                bakedScene.boundedShadowCastingObjectIndices;
            const java::ArrayList<int> &unboundedShadowObjects =
                bakedScene.unboundedShadowCastingObjectIndices;
            for (long int i = boundedShadowObjects.size() - 1; i >= 0; i--) {
                const int objectIndex = boundedShadowObjects.get(i);
                const TraceableObject *entry = bakedScene.traceableObjects.get(objectIndex);
                if (entry->getBounded() &&
                    !entry->getWorldBounds().intersectsRayBefore(
                        lightSourceRay,
                        lightSourceDepth - IntersectionTolerances::SMALL_TOLERANCE)) {
                    continue;
                }

                stats.getRayStatistics()->recordShadowRay();
                if (traceShadowObject(
                    bakedScene,
                    objectIndex,
                    &lightSourceRay,
                    localDepthQueue,
                    lightSourceDepth,
                    &lightColor,
                    traceService)) {
                    intersectionFound = true;
                    break;
                }
            }
            for (long int i = unboundedShadowObjects.size() - 1;
                !intersectionFound && i >= 0;
                i--) {
                const int objectIndex = unboundedShadowObjects.get(i);
                stats.getRayStatistics()->recordShadowRay();
                if (traceShadowObject(
                    bakedScene,
                    objectIndex,
                    &lightSourceRay,
                    localDepthQueue,
                    lightSourceDepth,
                    &lightColor,
                    traceService)) {
                    intersectionFound = true;
                    break;
                }
            }
        }

        // If light source was not blocked by any intervening object, then
        // calculate it's contribution to the object's overall illumination

        if (!intersectionFound) {
            if (texture->getObjectPhong() > 0.0) { // Phong Hilite
                PhongSpecularShader::shade(texture, &lightSourceRay, eye->getDirection(), surfaceNormal,
                    color, &lightColor, surfaceColor);
            }

            if (texture->getObjectSpecular() > 0.0) { // Specular Hilite
                BlinnPhongSpecularShader::shade(texture, &lightSourceRay, rEye, surfaceNormal,
                    color, &lightColor, surfaceColor);
            }

            if (texture->getObjectDiffuse() > 0.0) { // Normal Diffuse Illum.
                LambertShader::shade(texture, &lightSourceRay, surfaceNormal, color,
                    &lightColor, surfaceColor, attenuation);
            }
        }
    }
    eye->getIntersectionQueuePool()->push(localDepthQueue);
}
