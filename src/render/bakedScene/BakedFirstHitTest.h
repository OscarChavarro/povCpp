#ifndef __BAKED_FIRST_HIT_TEST__
#define __BAKED_FIRST_HIT_TEST__

#include "render/bakedScene/BakedScene.h"
#include "render/bakedScene/BakedTrace.h"
#include "render/bakedScene/SurfaceRuns.h"

// Exact test of the closest-hit query over BakedScene::preparedScene: the
// arithmetic, the bounds cull and the tie rule (the first object tested wins)
// are POV's. It keeps its own nearest hit, because POV accepts hits at any
// parameter that its intersectors return, so the interval the query offers is
// not used to reject. One object per ray.
class BakedFirstHitTest final {
  public:
    BakedFirstHitTest(
        const BakedScene &bakedScene, RayWithTracingState *ray, RaySharedCache &cache) :
        bakedScene(bakedScene), ray(ray), cache(cache),
        reciprocals(ray->getDirection()), found(false), nearestT(0.0), directObject(-1)
    {
    }

    // See SceneRayQuery::closestHitInRanges
    bool testRange(int first, int count, double /*minimumT*/, double &inOutBestT, bool anyHit, int &position)
    {
        return SurfaceRuns::testRange(bakedScene, *this, first, count, inOutBestT, anyHit, position);
    }

    template <DirectSurfaceRecord::Type TYPE>
    bool testPrimitive(int primitive, double /*maximumT*/, double *hitT)
    {
        const int objectIndex = bakedScene.getObjectIndex(primitive);
        if (bakedScene.preparedScene->isBounded(primitive) &&
            !AxisAlignedBoundingBox::intersectsRayBefore(bakedScene.preparedScene->getBounds(primitive),
                ray->getOrigin(), reciprocals, found && nearestT > 0.0 ? nearestT : 1e30)) {
            return false;
        }
        const DirectSurfaceRecord &surface = bakedScene.primitiveSurfaces.get(primitive);
        if (TYPE != DirectSurfaceRecord::Type::None) {
            Vector3Dd point;
            double t;
            if (!surface.firstHitOf<TYPE>(ray, point, t) || (found && !(t < nearestT))) {
                return false;
            }
            directObject = objectIndex;
            directPoint = point;
            nearestT = t;
        } else {
            if (!BakedTrace::traceFirstHit(bakedScene, objectIndex, ray, candidate, cache) ||
                (found && !(candidate.getIntersection().getT() < nearestT))) {
                return false;
            }
            directObject = -1;
            nearest = candidate;
            nearestT = nearest.getIntersection().getT();
        }
        found = true;
        *hitT = nearestT;
        return true;
    }

    bool hasHit() const { return found; }
    // The candidate of a direct surface is built here, once per ray
    IntersectionCandidate &getNearest()
    {
        if (directObject >= 0) {
            DirectSurfaceRecord::makeCandidate(
                *bakedScene.traceableObjects.get(directObject), directPoint, nearestT, nearest);
            directObject = -1;
        }
        return nearest;
    }

  private:
    const BakedScene &bakedScene;
    RayWithTracingState *ray;
    RaySharedCache &cache;
    const RaySlabReciprocals reciprocals;
    bool found;
    double nearestT;
    int directObject; // Object of the nearest hit when it is a direct surface, or -1
    Vector3Dd directPoint;
    IntersectionCandidate nearest;
    IntersectionCandidate candidate;
};

#endif
