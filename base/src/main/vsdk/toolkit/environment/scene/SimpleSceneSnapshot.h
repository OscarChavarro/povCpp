#ifndef __SIMPLE_SCENE_SNAPSHOT__
#define __SIMPLE_SCENE_SNAPSHOT__

#include "vsdk/toolkit/common/Entity.h"
#include "java/util/ArrayList.h"
class SimpleBody;
class Light;
class Background;
class CameraSnapshot;

/**
Immutable scene container used by the raytracer for a consistent render pass.

Frozen once prepared: `SimpleRaytracer.prepareAccelerationStructures` builds
the acceleration structures of its bodies (`ParallelRaytracer` calls it
before starting its threads), and from then on the snapshot and everything
it references are only read, by any number of threads, until the render
pass ends. Changing a body, its geometry or a light during the pass is not
allowed; a later pass takes a new snapshot, or prepares this one again
before tracing.
*/
class SimpleSceneSnapshot : public Entity {
private:
    java::ArrayList<SimpleBody*> simpleBodies;
    java::ArrayList<Light*> lights;
    Background* background;
    CameraSnapshot* cameraSnapshot;

public:
    SimpleSceneSnapshot(
        java::ArrayList<SimpleBody*>& simpleBodies,
        java::ArrayList<Light*>& lights,
        Background* background,
        CameraSnapshot* cameraSnapshot);

    ~SimpleSceneSnapshot();

    java::ArrayList<SimpleBody*>& getSimpleBodies();
    java::ArrayList<Light*>& getLights();
    Background* getBackground() const;
    CameraSnapshot* getCameraSnapshot() const;
};

#endif
