#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/AmbientLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"

static SimpleBody* createSphere(const Vector3Dd& position, const SimpleMaterial& material)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(new Sphere(1.0));
    body->setPosition(position);
    body->setRotation(Matrix4x4d());
    body->setRotationInverse(Matrix4x4d());
    body->setMaterial(new SimpleMaterial(material));
    return body;
}

static SimpleMaterial glass(double kt)
{
    SimpleMaterial m;
    return m.withRefractionCoefficient(kt).withIndexOfRefraction(1.5);
}

TEST(RefractionRenderTest, given_glassWithIndexOfAir_when_raytracing_then_sphereIsInvisible) {
    // 1. Arrange
    int width = 41;
    int height = 41;
    SimpleScene scene;
    Camera* camera = new Camera();
    camera->setPosition(Vector3Dd(-5, -5, 5));
    camera->setRotation(Matrix4x4d().eulerAnglesRotation(
        java::Math::toRadians(45), java::Math::toRadians(-35), 0));
    SimpleBackground* background = new SimpleBackground();
    background->setColor(0.2, 0.6, 0.4);
    scene.addCamera(camera);
    scene.addBackground(background);
    scene.addLight(new AmbientLight(ColorRgb(1, 1, 1)));
    SimpleMaterial clear;
    clear = clear.withAmbient(ColorRgb(0, 0, 0)).withDiffuse(ColorRgb(0, 0, 0))
                 .withSpecular(ColorRgb(0, 0, 0)).withRefractionCoefficient(1.0)
                 .withIndexOfRefraction(1.0);
    scene.addBody(createSphere(Vector3Dd(0, 0, 0), clear));
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    RendererConfiguration quality;
    RGBImageUncompressed image;
    image.init(width, height);

    SimpleRaytracer raytracer;
    RGBPixel corner;
    RGBPixel center;

    // Action
    raytracer.execute(&image, &quality, snapshot, 0, 0);
    image.getPixelRgb(0, 0, &corner);
    image.getPixelRgb(width / 2, height / 2, &center);

    // Assert
    EXPECT_EQ(corner.getR(), center.getR());
    EXPECT_EQ(corner.getG(), center.getG());
    EXPECT_EQ(corner.getB(), center.getB());
    delete snapshot;

    // Action
    // Control: the same sphere with a little ambient reflectance is seen at the center.
    scene.getSimpleBodies().get(0)->setMaterial(new SimpleMaterial(clear.withAmbient(ColorRgb(1, 0, 0))));
    snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    raytracer.execute(&image, &quality, snapshot, 0, 0);
    image.getPixelRgb(width / 2, height / 2, &center);

    // Assert
    EXPECT_NE(corner.getR(), center.getR());
    delete snapshot;
}

TEST(RefractionRenderTest, given_clearAndGlassSpheres_when_raytracing_then_secondaryRaysAreCounted) {
    // 1. Arrange
    int width = 41;
    int height = 41;
    SimpleScene scene;
    Camera* camera = new Camera();
    camera->setPosition(Vector3Dd(-5, -5, 5));
    camera->setRotation(Matrix4x4d().eulerAnglesRotation(
        java::Math::toRadians(45), java::Math::toRadians(-35), 0));
    SimpleBackground* background = new SimpleBackground();
    background->setColor(0.2, 0.6, 0.4);
    scene.addCamera(camera);
    scene.addBackground(background);
    scene.addLight(new AmbientLight(ColorRgb(1, 1, 1)));
    SimpleMaterial clear;
    clear = clear.withRefractionCoefficient(1.0).withIndexOfRefraction(1.0);
    scene.addBody(createSphere(Vector3Dd(0, 0, 0), clear));
    RendererConfiguration quality;
    RGBImageUncompressed image;
    image.init(width, height);

    // Index of air: the rays cross the sphere without bending
    SimpleSceneSnapshot* snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    SimpleRaytracer raytracer;

    // Action
    raytracer.execute(&image, &quality, snapshot, 0, 0);
    delete snapshot;
    RenderRayStatistics clearRays = raytracer.getRayStatistics();

    // Assert
    EXPECT_GT(clearRays.getTransmittedRays(), 0);
    EXPECT_EQ(clearRays.getRefractedRays(), 0);
    EXPECT_EQ(clearRays.getReflectedRays(), 0);
    // Every secondary ray is traced for its nearest hit as the camera rays
    EXPECT_EQ(clearRays.getRays(), (long long)width * height + clearRays.getTransmittedRays());

    // Action
    // Glass: the same paths are bent (and may be totally reflected inside)
    raytracer.clearRayStatistics();
    scene.getSimpleBodies().get(0)->setMaterial(new SimpleMaterial(glass(1.0)));
    snapshot = scene.exportToSimpleSceneSnapshot(width, height);
    raytracer.execute(&image, &quality, snapshot, 0, 0);
    delete snapshot;
    const RenderRayStatistics& glassRays = raytracer.getRayStatistics();

    // Assert
    EXPECT_GT(glassRays.getRefractedRays(), 0);
    EXPECT_EQ(glassRays.getTransmittedRays(), 0);
    EXPECT_EQ(glassRays.getRays(), (long long)width * height + glassRays.getReflectedRays()
        + glassRays.getRefractedRays() + glassRays.getTransmittedRays());
}
