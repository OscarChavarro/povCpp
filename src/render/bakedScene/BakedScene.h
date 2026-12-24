#ifndef __BAKED_SCENE__
#define __BAKED_SCENE__

#include "render/bakedScene/BakedSceneKinds.h"
#include "render/bakedScene/CsgOperandRecord.h"
#include "render/bakedScene/DirectSurfaceRecord.h"
#include "render/bakedScene/OperandCullBins.h"
#include "render/bakedScene/CsgProgram.h"
#include "render/bakedScene/TraceableObject.h"
#include "render/bakedScene/CompositeRecord.h"
#include "render/bakedScene/BakedSceneStatistics.h"
#include "vsdk/toolkit/environment/scene/PreparedScene.h"

class BakedScene {
  public:
    using TraceKind = BakedSceneTraceKind;
    using CsgAlgorithm = BakedSceneCsgAlgorithm;
    using CsgPlanKind = BakedSceneCsgPlanKind;
    using CsgOperandKind = BakedSceneCsgOperandKind;

    BakedScene() = default;
    BakedScene(const BakedScene &) = delete;
    BakedScene &operator=(const BakedScene &) = delete;
    ~BakedScene()
    {
        clearOwnedContents();
        delete statistics;
    }

    void clearOwnedContents()
    {
        for (long int i = 0; i < traceableObjects.size(); i++) {
            delete traceableObjects.get(i);
        }
        traceableObjects.clear();
        directSurfaces.clear();
        primitiveSurfaces.clear();
        for (long int i = 0; i < csgPrograms.size(); i++) {
            delete csgPrograms.get(i);
        }
        csgPrograms.clear();
        for (long int i = 0; i < operandCullBinsStorage.size(); i++) {
            delete operandCullBinsStorage.get(i);
        }
        operandCullBinsStorage.clear();
        for (long int i = 0; i < composites.size(); i++) {
            delete composites.get(i);
        }
        composites.clear();
        delete preparedScene;
        preparedScene = nullptr;
    }

    // Index in traceableObjects of a primitive of preparedScene. It is also
    // its material index: the traceable object holds the surface textures.
    int getObjectIndex(int primitive) const
    {
        return preparedScene->getFirstMaterialIndex(primitive);
    }

    java::ArrayList<TraceableObject *> traceableObjects;
    // Ray test of each traceable object, by value
    java::ArrayList<DirectSurfaceRecord> directSurfaces;
    // The same of each primitive of preparedScene, contiguous in its order
    java::ArrayList<DirectSurfaceRecord> primitiveSurfaces;
    java::ArrayList<CsgProgram *> csgPrograms;
    java::ArrayList<OperandCullBins *> operandCullBinsStorage;
    java::ArrayList<CompositeRecord *> composites;
    java::ArrayList<int> topLevelObjectIndices;
    // Vitral's geometric kernel over the top level objects (SceneRayQuery):
    // the bounded ones and then the unbounded ones, each from last to first,
    // the order that decides between hits at equal distances.
    PreparedScene *preparedScene = nullptr;
    BakedSceneStatistics *statistics = nullptr;
};

#endif
