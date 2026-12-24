#ifndef __SURFACE_RUNS__
#define __SURFACE_RUNS__

#include "render/bakedScene/BakedScene.h"

// The range test of BakedScene::preparedScene (SceneRayQuery::closestHitInRanges)
// with two levels of dispatch: one switch per run of consecutive objects of the
// same type of surface, and a loop per type over their contiguous records. The
// order of the objects does not change: POV's ties depend on it.
//
// TEST has `template <DirectSurfaceRecord::Type TYPE> bool testPrimitive(int
// primitive, double maximumT, double *hitT)`.
class SurfaceRuns {
  public:
    template <class TEST>
    static bool testRange(const BakedScene &bakedScene, TEST &test, int first, int count,
        double &inOutBestT, bool anyHit, int &position)
    {
        const PreparedScene &scene = *bakedScene.preparedScene;
        const int end = first + count;
        bool found = false;
        for (int i = first; i < end && !(anyHit && found);) {
            const int runEnd = scene.getRunEnd(i) < end ? scene.getRunEnd(i) : end;
            switch (static_cast<DirectSurfaceRecord::Type>(scene.getType(i))) {
            case DirectSurfaceRecord::Type::Quadric:
                found |= testRun<DirectSurfaceRecord::Type::Quadric>(test, i, runEnd, inOutBestT, anyHit, position);
                break;
            case DirectSurfaceRecord::Type::Sphere:
                found |= testRun<DirectSurfaceRecord::Type::Sphere>(test, i, runEnd, inOutBestT, anyHit, position);
                break;
            case DirectSurfaceRecord::Type::Plane:
                found |= testRun<DirectSurfaceRecord::Type::Plane>(test, i, runEnd, inOutBestT, anyHit, position);
                break;
            case DirectSurfaceRecord::Type::None:
                found |= testRun<DirectSurfaceRecord::Type::None>(test, i, runEnd, inOutBestT, anyHit, position);
                break;
            }
            i = runEnd;
        }
        return found;
    }

  private:
    template <DirectSurfaceRecord::Type TYPE, class TEST>
    static bool testRun(TEST &test, int first, int end, double &inOutBestT, bool anyHit, int &position)
    {
        bool found = false;
        for (int i = first; i < end; i++) {
            double hitT;
            if (test.template testPrimitive<TYPE>(i, inOutBestT, &hitT)) {
                found = true;
                inOutBestT = hitT;
                position = i;
                if (anyHit) {
                    break;
                }
            }
        }
        return found;
    }
};

#endif
