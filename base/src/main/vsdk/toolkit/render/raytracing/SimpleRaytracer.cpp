#include "java/lang/Double.h"
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitor.h"
#include "vsdk/toolkit/media/Image.h"
#include "vsdk/toolkit/media/NormalMap.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"
#include "vsdk/toolkit/media/ZBuffer.h"
#include "vsdk/toolkit/render/raytracing/DepthBufferEncoder.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/background/Background.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/render/raytracing/RasterTileArea.h"
#include "vsdk/toolkit/render/raytracing/RasterTileGenerator.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"
#include "vsdk/toolkit/render/raytracing/SnellRefraction.h"
#include "vsdk/toolkit/render/shaders/Shader.h"
#include "vsdk/toolkit/render/shaders/ShaderSelector.h"
SimpleRaytracer::SimpleRaytracer() : workspace(MAX_RECURSION_LEVEL)
{
}

const RenderRayStatistics& SimpleRaytracer::getRayStatistics() const
{
    return workspace.rayStatistics;
}

void SimpleRaytracer::clearRayStatistics()
{
    workspace.rayStatistics.clear();
}

bool SimpleRaytracer::hasNonAmbientLights(java::ArrayList<Light*>& lights)
{ for (long int i=0;i<lights.size();i++) if (lights.get(i) && !lights.get(i)->isAmbient()) return true; return false; }

bool SimpleRaytracer::isReflective(SimpleMaterial* material)
{ return material != 0 && material->getReflectionCoefficient() > 0; }

bool SimpleRaytracer::isTransmissive(SimpleMaterial* material)
{ return material != 0 && material->getRefractionCoefficient() > 0; }

RenderContext SimpleRaytracer::buildRenderContext(const RendererConfiguration* qualitySelection,java::ArrayList<Light*>& lights)
{
    Shader* localShader = ShaderSelector::select(qualitySelection);
    bool localLightingEnabled =
        qualitySelection->getShadingType() != RendererConfiguration::SHADING_TYPE_NOLIGHT &&
        hasNonAmbientLights(lights);
    return RenderContext(localLightingEnabled, qualitySelection->isTextureSet(), qualitySelection->isBumpMapSet(), localShader);
}

int SimpleRaytracer::buildSurfaceDetailMask(SimpleMaterial* material, Image* texture, NormalMap* normalMap, const RenderContext& renderContext)
{
    bool objectReflective = isReflective(material) || isTransmissive(material);
    bool needsPoint = renderContext.localLightingEnabled || objectReflective;
    bool needsNormal = needsPoint;
    bool needsUv = (renderContext.textureEnabled && texture != 0) || ((renderContext.localLightingEnabled || objectReflective) && normalMap != 0);
    bool needsTangent = (renderContext.localLightingEnabled || objectReflective) && normalMap != 0;
    int detailMask = RayHit::DETAIL_NONE;
    if (needsPoint) detailMask |= RayHit::DETAIL_POINT;
    if (needsNormal) detailMask |= RayHit::DETAIL_NORMAL;
    if (needsUv) detailMask |= RayHit::DETAIL_UV;
    if (needsTangent) detailMask |= RayHit::DETAIL_TANGENT;
    return detailMask;
}

void SimpleRaytracer::captureBodyVersions(java::ArrayList<SimpleBody*>& bodies, java::ArrayList<long long>& out)
{ for (long int i=0;i<bodies.size();i++) out.add(bodies.get(i)->getModificationVersion()); }

void SimpleRaytracer::assertSceneUnmodifiedDuringRender(java::ArrayList<long long>& expected,java::ArrayList<SimpleBody*>& bodies)
{
    if ( expected.size() != bodies.size() ) {
        Logger::reportMessage("SimpleRaytracer", Logger::ERROR, "assertSceneUnmodifiedDuringRender", "Scene bodies list changed while raytracing");
        throw VSDKFatalException("Scene bodies list changed while raytracing");
    }
    for ( long int i = 0; i < bodies.size(); i++ ) {
        if ( bodies.get(i)->getModificationVersion() != expected.get(i) ) {
            Logger::reportMessage("SimpleRaytracer", Logger::ERROR, "assertSceneUnmodifiedDuringRender", "SimpleBody modified while raytracing");
            throw VSDKFatalException("SimpleBody modified while raytracing");
        }
    }
}

Ray SimpleRaytracer::generateRay(const CameraSnapshot* c, int x, int y)
{
    double viewportXSize = c->getViewportXSize();
    double viewportYSize = c->getViewportYSize();
    double pixelCenterX = (double)x + 0.5;
    double pixelCenterY = (double)y + 0.5;
    double u = (pixelCenterX - viewportXSize/2.0) / viewportXSize;
    double v = ((viewportYSize - pixelCenterY) - viewportYSize/2.0) / viewportYSize;

    if ( c->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        Vector3Dd left = c->getLeft(); Vector3Dd up = c->getUp(); Vector3Dd front = c->getFront(); Vector3Dd eye = c->getEyePosition();
        double fovFactor = viewportXSize/viewportYSize;
        double duScale = (-fovFactor) * (2*u/c->getOrthogonalZoom());
        double dvScale = 2*v/c->getOrthogonalZoom();
        Vector3Dd origin(eye.x()+left.x()*duScale+up.x()*dvScale, eye.y()+left.y()*duScale+up.y()*dvScale, eye.z()+left.z()*duScale+up.z()*dvScale);
        return Ray(origin, front);
    }

    Vector3Dd rw = c->getRightWithScale();
    Vector3Dd uw = c->getUpWithScale();
    Vector3Dd dir = c->getDir();
    Vector3Dd direction(rw.x()*u + uw.x()*v + dir.x(), rw.y()*u + uw.y()*v + dir.y(), rw.z()*u + uw.z()*v + dir.z());
    return Ray(c->getEyePosition(), direction);
}

void SimpleRaytracer::prepareSurfaceHit(SimpleBody* nearestObject, const SceneObjectRenderData& objectData, const Ray& hitRay, const RayHit& firstHit, RayHit* outHit)
{
    outHit->reset(objectData.detailMask);
    outHit->setRay(hitRay);
    // The primitive of the first-hit query, so the geometry need not search it again
    outHit->setMeshIndex(firstHit.getMeshIndex());
    outHit->setTriangleIndex(firstHit.getTriangleIndex());
    if ( objectData.detailMask != RayHit::DETAIL_NONE ) {
        nearestObject->doExtraInformation(hitRay, hitRay.getT(), outHit);
        outHit->setRay(hitRay);
    }
    if ( !outHit->needsTextureCoordinates() ) outHit->texture = 0;
    else if ( outHit->texture == 0 ) outHit->texture = objectData.texture;
    if ( !outHit->needsTextureCoordinates() || !outHit->needsNormal() || !outHit->needsTangent() ) outHit->normalMap = 0;
    else if ( outHit->normalMap == 0 ) outHit->normalMap = objectData.normalMap;
}

SimpleMaterial* SimpleRaytracer::resolveMaterial(RayHit* hit, const SceneObjectRenderData& objectData)
{ return hit->material != 0 ? hit->material : objectData.material; }

ColorRgb SimpleRaytracer::evaluateIlluminationModel(RayHit* info,double viewX,double viewY,double viewZ,java::ArrayList<Light*>& lights,java::ArrayList<SimpleBody*>& objects,const SceneRenderCache& cache,Background* background,SimpleMaterial* material,RenderContext& renderContext,int recursions,int recursionLevel)
{
    Shader::LocalShadingResult localShading = renderContext.localShader->shadeLocal(info, viewX, viewY, viewZ, lights, objects, material, &workspace);
    Vector3Dd surfaceNormal = localShading.normal;
    double outR = localShading.color.r(), outG = localShading.color.g(), outB = localShading.color.b();
    double nx = surfaceNormal.x(), ny = surfaceNormal.y(), nz = surfaceNormal.z();

    double kr = material->getReflectionCoefficient();
    if ( kr > 0 && recursions > 0 ) {
        double t = viewX*nx + viewY*ny + viewZ*nz;
        if ( t > 0 ) {
            double twoT = 2*t;
            double rx = twoT*nx - viewX, ry = twoT*ny - viewY, rz = twoT*nz - viewZ;
            Vector3Dd reflect(rx, ry, rz);
            Vector3Dd poffset(info->point.x() + VSDK::EPSILON*rx, info->point.y() + VSDK::EPSILON*ry, info->point.z() + VSDK::EPSILON*rz);
            Ray reflectedRay(poffset, reflect);
            workspace.rayStatistics.recordReflectedRay();
            ColorRgb rcolor = shadeSecondaryRay(reflectedRay, lights, objects, cache, background, renderContext, recursions, recursionLevel);
            outR += rcolor.r() * kr; outG += rcolor.g() * kr; outB += rcolor.b() * kr;
        }
    }

    double kt = material->getRefractionCoefficient();
    if ( kt > 0 && recursions > 0 ) {
        ColorRgb tcolor = shadeTransmission(info, viewX, viewY, viewZ, surfaceNormal, lights, objects, cache, background, material, renderContext, recursions, recursionLevel);
        outR += tcolor.r() * kt; outG += tcolor.g() * kt; outB += tcolor.b() * kt;
    }

    return ColorRgb(outR > 1 ? 1 : outR, outG > 1 ? 1 : outG, outB > 1 ? 1 : outB);
}

ColorRgb SimpleRaytracer::shadeSecondaryRay(const Ray& ray,java::ArrayList<Light*>& lights,java::ArrayList<SimpleBody*>& objects,const SceneRenderCache& cache,Background* background,RenderContext& renderContext,int recursions,int recursionLevel)
{
    RayHit* secondaryHit = &workspace.reflectionHits.get(recursionLevel);
    int nearestObjectIndex = selectNearestThingInRayDirection(ray, objects, secondaryHit, &workspace.traversalCandidateHit,
        &workspace.rayQuery);
    if ( nearestObjectIndex < 0 ) return background->colorInDireccion(ray.getDirection());
    SimpleBody* nearestObject = objects.get(nearestObjectIndex);
    const SceneObjectRenderData& objectData = cache.objects.get(nearestObjectIndex);
    RayHit* subInfo = &workspace.shadingHits.get(recursionLevel + 1);
    Ray hitRay = ray.withT(secondaryHit->getHitDistance());
    prepareSurfaceHit(nearestObject, objectData, hitRay, *secondaryHit, subInfo);
    return evaluateIlluminationModel(subInfo, -ray.getDirection().x(), -ray.getDirection().y(), -ray.getDirection().z(), lights, objects, cache, background, resolveMaterial(subInfo, objectData), renderContext, recursions - 1, recursionLevel + 1);
}

/**
Transmitted branch of the illumination model [WHIT1980]: the direction comes
from Snell's law, n1 sin(i) = n2 sin(t), with n1 the index of the medium the
ray travels in and n2 that of the medium past the surface. A ray arriving on
the side opposite to the surface normal leaves the solid, so n2 is the index
of the enclosing medium (`TraceWorkspace::mediumIndices`). Without a real
solution the light is totally reflected inside the current medium.
*/
ColorRgb SimpleRaytracer::shadeTransmission(RayHit* info,double viewX,double viewY,double viewZ,const Vector3Dd& surfaceNormal,java::ArrayList<Light*>& lights,java::ArrayList<SimpleBody*>& objects,const SceneRenderCache& cache,Background* background,SimpleMaterial* material,RenderContext& renderContext,int recursions,int recursionLevel)
{
    java::ArrayList<double>& media = workspace.mediumIndices;
    double nx = surfaceNormal.x(), ny = surfaceNormal.y(), nz = surfaceNormal.z();
    double length = std::sqrt(nx*nx + ny*ny + nz*nz);
    double vlength = std::sqrt(viewX*viewX + viewY*viewY + viewZ*viewZ);
    if ( length <= 0 || vlength <= 0 ) return ColorRgb(0, 0, 0);
    nx /= length; ny /= length; nz /= length;
    double vx = viewX/vlength, vy = viewY/vlength, vz = viewZ/vlength;
    double cosI = vx*nx + vy*ny + vz*nz;
    bool entering = cosI > 0;
    if ( !entering ) { nx = -nx; ny = -ny; nz = -nz; cosI = -cosI; }

    double currentIndex = media.size() > 0 ? media.get(media.size() - 1) : 1.0;
    double materialIndex = material->getIndexOfRefraction();
    double n1, n2;
    if ( entering ) { n1 = currentIndex; n2 = materialIndex; }
    else { n1 = materialIndex; n2 = media.size() > 1 ? media.get(media.size() - 2) : 1.0; }
    Vector3Dd towardViewer(vx, vy, vz);
    Vector3Dd normal(nx, ny, nz);
    Vector3Dd direction;
    bool totalInternalReflection = !SnellRefraction::refract(towardViewer, normal, n1 / n2, &direction);
    if ( totalInternalReflection ) {
        direction = SnellRefraction::reflect(towardViewer, normal);
        workspace.rayStatistics.recordReflectedRay();
    } else if ( n1 != n2 ) {
        workspace.rayStatistics.recordRefractedRay();
    } else {
        workspace.rayStatistics.recordTransmittedRay();
    }
    double dx = direction.x(), dy = direction.y(), dz = direction.z();
    Vector3Dd origin(info->point.x() + VSDK::EPSILON*dx, info->point.y() + VSDK::EPSILON*dy, info->point.z() + VSDK::EPSILON*dz);
    Ray transmittedRay(origin, Vector3Dd(dx, dy, dz));

    // The medium stack follows the ray: entering pushes the solid's index,
    // leaving pops it; both are undone once the branch is traced.
    double removedIndex = 0;
    bool pushed = false, popped = false;
    if ( !totalInternalReflection ) {
        if ( entering ) { media.add(materialIndex); pushed = true; }
        else if ( media.size() > 0 ) { removedIndex = media.get(media.size() - 1); media.remove(media.size() - 1); popped = true; }
    }
    ColorRgb color = shadeSecondaryRay(transmittedRay, lights, objects, cache, background, renderContext, recursions, recursionLevel);
    if ( pushed ) media.remove(media.size() - 1);
    if ( popped ) media.add(removedIndex);
    return color;
}

int SimpleRaytracer::selectNearestThingInRayDirection(const Ray& inRay,java::ArrayList<SimpleBody*>& bodies,RayHit* outHit,RayHit* candidateHit,
    RayQueryWorkspace* rayQuery)
{
    double nearestDistance = 1e308; int nearestIndex = -1; int nearestMesh = -1; int nearestTriangle = -1;
    candidateHit->setStoreRay(false);
    workspace.rayStatistics.recordRay();
    rayQuery->getStatistics().recordSceneTraversal();
    for ( long int i=0; i<bodies.size(); i++ ) {
        candidateHit->resetForDistanceOnly();
        rayQuery->getStatistics().recordObjectIntersectionTest();
        if ( bodies.get(i)->doIntersectionFirstHit(inRay, candidateHit, rayQuery) ) {
            double d = candidateHit->getHitDistance();
            if ( d < nearestDistance && d > VSDK::EPSILON ) { nearestDistance = d; nearestIndex = (int)i; nearestMesh = candidateHit->getMeshIndex(); nearestTriangle = candidateHit->getTriangleIndex(); }
        }
    }
    if ( nearestIndex >= 0 && outHit != 0 ) { outHit->resetForDistanceOnly(); outHit->setHitDistance(nearestDistance); outHit->setMeshIndex(nearestMesh); outHit->setTriangleIndex(nearestTriangle); }
    return nearestIndex;
}

ColorRgb SimpleRaytracer::followRayPath(const Ray& inRay,java::ArrayList<SimpleBody*>& bodies,java::ArrayList<Light*>& lights,Background* background,RenderContext& renderContext,const SceneRenderCache& cache)
{
    RayHit* hitInfo = &workspace.nearestHit;
    int nearestIndex = selectNearestThingInRayDirection(inRay, bodies, hitInfo, &workspace.traversalCandidateHit,
        &workspace.rayQuery);
    if ( nearestIndex >= 0 ) {
        SimpleBody* nearestObject = bodies.get(nearestIndex);
        const SceneObjectRenderData& objectData = cache.objects.get(nearestIndex);
        Ray primaryHitRay = inRay.withT(hitInfo->getHitDistance());
        RayHit* shadingInfo = &workspace.shadingHits.get(0);
        prepareSurfaceHit(nearestObject, objectData, primaryHitRay, *hitInfo, shadingInfo);
        return evaluateIlluminationModel(shadingInfo, -inRay.getDirection().x(), -inRay.getDirection().y(), -inRay.getDirection().z(), lights, bodies, cache, background, resolveMaterial(shadingInfo, objectData), renderContext, MAX_RECURSION_LEVEL, 0);
    }
    // No hit: the primary distance is read to export depth buffers
    hitInfo->setHitDistance(java::Double::POSITIVE_INFINITY);
    return background->colorInDireccion(inRay.getDirection());
}

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewport,const RendererConfiguration* q,SimpleSceneSnapshot* sceneSnapshot,ProgressMonitor* report)
{ execute(inoutViewport, q, sceneSnapshot, report, 0, 0, 0, inoutViewport->getXSize(), inoutViewport->getYSize()); }

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewport,const RendererConfiguration* q,SimpleSceneSnapshot* sceneSnapshot,ProgressMonitor* report,ZBuffer* depthmap)
{ execute(inoutViewport, q, sceneSnapshot, report, depthmap, 0, 0, inoutViewport->getXSize(), inoutViewport->getYSize()); }

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewport,const RendererConfiguration* q,SimpleSceneSnapshot* sceneSnapshot,ProgressMonitor* liveReport,ZBuffer* outDepthmap,int limx1,int limy1,int limx2,int limy2)
{ execute(inoutViewport, q, sceneSnapshot, liveReport, outDepthmap, DepthBufferMode::RAY_DISTANCE, limx1, limy1, limx2, limy2); }

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewport,const RendererConfiguration* q,SimpleSceneSnapshot* sceneSnapshot,ProgressMonitor* liveReport,ZBuffer* outDepthmap,DepthBufferMode depthMode,int limx1,int limy1,int limx2,int limy2)
{
    if ( outDepthmap != 0 && depthMode != DepthBufferMode::NONE ) {
        DepthBufferEncoder depthEncoder(depthMode, sceneSnapshot->getCameraSnapshot());
        execute(inoutViewport, q, sceneSnapshot, liveReport, outDepthmap, &depthEncoder, limx1, limy1, limx2, limy2);
        return;
    }
    execute(inoutViewport, q, sceneSnapshot, liveReport, outDepthmap, (const DepthBufferEncoder*)0, limx1, limy1, limx2, limy2);
}

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewport,const RendererConfiguration* q,SimpleSceneSnapshot* sceneSnapshot,ProgressMonitor* liveReport,ZBuffer* outDepthmap,const DepthBufferEncoder* depthEncoder,int limx1,int limy1,int limx2,int limy2)
{ execute(inoutViewport, q, sceneSnapshot->getSimpleBodies(), sceneSnapshot->getLights(), sceneSnapshot->getBackground(), sceneSnapshot->getCameraSnapshot(), liveReport, depthEncoder != 0 ? outDepthmap : 0, depthEncoder, limx1, limy1, limx2, limy2); }

void SimpleRaytracer::prepareAccelerationStructures(java::ArrayList<SimpleBody*>& bodies, const RendererConfiguration* q)
{
    const TriangleMeshAccelerationMethod method = q != 0 ?
        q->getMeshAccelerationMethod() : RendererConfiguration().getMeshAccelerationMethod();
    for ( long int i=0; i<bodies.size(); i++ ) {
        Geometry* geometry = bodies.get(i)->getGeometry();
        TriangleMesh* mesh = dynamic_cast<TriangleMesh*>(geometry);
        if ( mesh != 0 ) { mesh->prepareAccelerationStructure(method); continue; }
        TriangleMeshGroup* group = dynamic_cast<TriangleMeshGroup*>(geometry);
        if ( group != 0 ) group->prepareAccelerationStructures(method);
    }
}

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewport,const RendererConfiguration* q,java::ArrayList<SimpleBody*>& bodies,java::ArrayList<Light*>& lights,Background* bg,const CameraSnapshot* cameraSnapshot,ProgressMonitor* liveReport,ZBuffer* outDepthmap,const DepthBufferEncoder* depthEncoder,int limx1,int limy1,int limx2,int limy2)
{
    prepareAccelerationStructures(bodies, q);
    RenderContext renderContext = buildRenderContext(q, lights);
    SceneRenderCache cache;
    for ( long int i=0; i<bodies.size(); i++ ) {
        SceneObjectRenderData d;
        d.material = bodies.get(i)->getMaterial();
        d.texture = renderContext.textureEnabled ? bodies.get(i)->getTexture() : 0;
        d.normalMap = renderContext.bumpMappingEnabled ? bodies.get(i)->getNormalMap() : 0;
        d.detailMask = buildSurfaceDetailMask(d.material, d.texture, d.normalMap, renderContext);
        cache.objects.add(d);
    }

    java::ArrayList<long long> versions;
    captureBodyVersions(bodies, versions);
    RasterTileGenerator tileGenerator(TILE_STRATEGY, inoutViewport, limx1, limy1, limx2 - limx1, limy2 - limy1, TILE_WORKERS_HINT);
    const java::ArrayList<RasterTileArea>& tiles = tileGenerator.getTiles();
    RGBPixel outputPixel;

    if ( liveReport ) liveReport->begin();
    for ( long int ti=0; ti<tiles.size(); ti++ ) {
        const RasterTileArea& tile = tiles.get(ti);
        Image* tileImage = tile.getImage();
        for ( int y = tile.getStartY(); y < tile.getEndY(); y++ ) {
            assertSceneUnmodifiedDuringRender(versions, bodies);
            if ( liveReport ) liveReport->update(0, inoutViewport->getYSize(), y);
            for ( int x = tile.getStartX(); x < tile.getEndX(); x++ ) {
                workspace.rayQuery.getStatistics().recordPrimaryRay();
                Ray ray = generateRay(cameraSnapshot, x, y);
                ColorRgb color = followRayPath(ray, bodies, lights, bg, renderContext, cache);
                if ( outDepthmap ) outDepthmap->setDepth(x, y, depthEncoder->encode(ray.getOrigin(), ray.getDirection(), workspace.nearestHit.getHitDistance()));
                outputPixel.r = (char)(255 * color.r()); outputPixel.g = (char)(255 * color.g()); outputPixel.b = (char)(255 * color.b());
                tileImage->putPixelRgb(x, y, &outputPixel);
            }
        }
    }
    // The counts of this thread reach the totals once per call
    RaytraceStatistics::merge(workspace.rayQuery.getStatistics());
    if ( liveReport ) liveReport->end();
    delete renderContext.localShader;
}
