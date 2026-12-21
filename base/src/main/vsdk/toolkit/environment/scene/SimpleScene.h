#ifndef __SIMPLE_SCENE__
#define __SIMPLE_SCENE__

#include "vsdk/toolkit/common/Entity.h"
#include "java/util/ArrayList.h"
class SimpleBody;
class Light;
class Background;
class Camera;
class CameraSnapshot;
class Image;
class NormalMap;
class SimpleSceneSnapshot;

class SimpleScene : public Entity {
private:
    java::ArrayList<SimpleBody*> simpleBodies;
    java::ArrayList<Light*> lights;
    java::ArrayList<Background*> backgrounds;
    java::ArrayList<Camera*> cameras;
    // Resources shared by reference among bodies and backgrounds.
    java::ArrayList<Image*> images;
    java::ArrayList<NormalMap*> normalMaps;
    int activeCameraIndex;
    int activeBackgroundIndex;

public:
    SimpleScene();
    virtual ~SimpleScene();

    void clearOwnedElements();
    /**
    Gives every element this scene owns (bodies, lights, backgrounds,
    cameras, and the images and normal maps they reference) to `target`,
    after the ones it has; this scene is left empty, as
    `clearOwnedElements` leaves it, and deletes none of them. The active
    camera and background indexes of `target` are not changed.
    */
    void transferOwnedElementsTo(SimpleScene* target);

    int getActiveCameraIndex() const;
    int getActiveBackgroundIndex() const;
    void setActiveCameraIndex(int i);
    void setActiveBackgroundIndex(int i);

    void addBody(SimpleBody* b);
    void addCamera(Camera* c);
    void addBackground(Background* b);
    void addLight(Light* l);
    /**
    Takes ownership of an image that bodies (`SimpleBody::setTextureReference`)
    or backgrounds reference; it is deleted with the scene's other elements.
    */
    void addImage(Image* image);
    /**
    Takes ownership of a normal map that bodies reference
    (`SimpleBody::setNormalMapReference`).
    */
    void addNormalMap(NormalMap* normalMap);
    const java::ArrayList<Image*>& getImages() const { return images; }
    const java::ArrayList<NormalMap*>& getNormalMaps() const { return normalMaps; }

    java::ArrayList<SimpleBody*>& getSimpleBodies();
    const java::ArrayList<SimpleBody*>& getSimpleBodies() const { return simpleBodies; }
    java::ArrayList<Light*>& getLights();
    const java::ArrayList<Light*>& getLights() const { return lights; }
    java::ArrayList<Background*>& getBackgrounds();
    const java::ArrayList<Background*>& getBackgrounds() const { return backgrounds; }
    java::ArrayList<Camera*>& getCameras();
    const java::ArrayList<Camera*>& getCameras() const { return cameras; }

    void setSimpleBodies(java::ArrayList<SimpleBody*>& simpleBodies);
    void setLights(java::ArrayList<Light*>& lights);
    void setBackgrounds(java::ArrayList<Background*>& backgrounds);
    void setCameras(java::ArrayList<Camera*>& cameras);

    Background* getActiveBackground() const;
    Camera* getActiveCamera() const;

    virtual SimpleSceneSnapshot* exportToSimpleSceneSnapshot();
    virtual SimpleSceneSnapshot* exportToSimpleSceneSnapshot(int viewportXSize, int viewportYSize);
    SimpleSceneSnapshot* exportToSimpleSceneSnapshot(CameraSnapshot* cameraSnapshot, Background* background);
};

#endif
