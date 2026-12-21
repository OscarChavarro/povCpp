#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/media/NormalMap.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"

TEST(SimpleSceneTest, TransferGivesEveryOwnedElementAndTheSharedResources) {
    // 1. Arrange
    SimpleScene target;
    target.addCamera(new Camera());
    SimpleScene* source = new SimpleScene();
    RGBImageUncompressed* image = new RGBImageUncompressed();
    image->init(2, 2);
    NormalMap* normalMap = new NormalMap();
    SimpleBody* body = new SimpleBody();
    body->setGeometry(new Sphere(1.0));
    body->setTextureReference(image);
    body->setNormalMapReference(normalMap);
    source->addBody(body);
    source->addImage(image);
    source->addNormalMap(normalMap);
    source->addLight(new PointLight(Vector3Dd(0, 0, 1), ColorRgb(1, 1, 1)));
    source->addBackground(new SimpleBackground());
    source->addCamera(new Camera());
    source->addCamera(new Camera());
    source->setActiveCameraIndex(1);

    // 2. Act
    source->transferOwnedElementsTo(&target);
    // Deleting the source must not delete what it gave
    delete source;

    // 3. Assert
    ASSERT_EQ(target.getSimpleBodies().size(), 1);
    EXPECT_EQ(target.getSimpleBodies().get(0), body);
    EXPECT_EQ(target.getLights().size(), 1);
    EXPECT_EQ(target.getBackgrounds().size(), 1);
    EXPECT_EQ(target.getCameras().size(), 3);
    EXPECT_EQ(target.getActiveCameraIndex(), 0);
    ASSERT_EQ(target.getImages().size(), 1);
    EXPECT_EQ(target.getImages().get(0), image);
    ASSERT_EQ(target.getNormalMaps().size(), 1);
    EXPECT_EQ(target.getNormalMaps().get(0), normalMap);
    EXPECT_EQ(body->getTexture(), image);
    EXPECT_EQ(image->getXSize(), 2);
    EXPECT_EQ(body->getNormalMap(), normalMap);
}
