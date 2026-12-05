#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"

/*
C++ counterpart of Java's `RayGizmoPresentationTest`. The head light is given
by the caller (see `RayGizmo::selectLights`), and the list of lights is a
reference, so only the empty one of the Java null and empty cases applies.
*/
namespace {
const double EPS = 1.0e-9;
}

TEST(RayGizmoPresentationTest, given_noLights_when_selected_then_aWhiteLightIsAtTheCamera)
{
    // 1. Arrange
    Camera camera;
    camera.setPosition(Vector3Dd(1, 2, 3));
    java::ArrayList<Light*> empty;
    PointLight headLight(Vector3Dd(0, 0, 0), ColorRgb(0, 0, 0));

    // Action
    java::ArrayList<Light*> fromEmpty = RayGizmo::selectLights(empty, &camera,
                                                              &headLight);

    // Assert
    ASSERT_EQ(fromEmpty.size(), 1);
    EXPECT_LT(Vector3Dd::distance(fromEmpty.get(0)->getPosition(),
                                  Vector3Dd(1, 2, 3)), EPS);
    EXPECT_EQ(fromEmpty.get(0)->getEmission().distance(ColorRgb(1, 1, 1)), 0.0);
}

TEST(RayGizmoPresentationTest, given_sceneLights_when_selected_then_areKept)
{
    // 1. Arrange
    PointLight light(Vector3Dd(0, 0, 9), ColorRgb(1, 0, 0));
    java::ArrayList<Light*> lights;
    lights.add(&light);
    Camera camera;
    PointLight headLight(Vector3Dd(0, 0, 0), ColorRgb(0, 0, 0));

    // Action
    java::ArrayList<Light*> selected = RayGizmo::selectLights(lights, &camera,
                                                             &headLight);

    // Assert
    ASSERT_EQ(selected.size(), 1);
    EXPECT_EQ(selected.get(0), &light);
}

TEST(RayGizmoPresentationTest, given_surfaceQualityAndMaterial_when_created_then_areLitSurfacesInYellow)
{
    // Action
    RendererConfiguration quality = RayGizmo::createSurfaceQuality();
    SimpleMaterial material = RayGizmo::createRollIndicatorMaterial();

    // Assert
    EXPECT_TRUE(quality.isSurfacesSet());
    EXPECT_FALSE(quality.isWiresSet());
    EXPECT_FALSE(quality.isPointsSet());
    EXPECT_FALSE(quality.isTextureSet());
    EXPECT_NEAR(material.getDiffuse().distance(ColorRgb(1.0, 0.9, 0.0)), 0.0,
                EPS);
    EXPECT_EQ(material.getPhongExponent(), 64.0);
}

TEST(RayGizmoPresentationTest, given_rollAngle_when_transformationAsked_then_turnsTheArrowFrameAroundZ)
{
    // 1. Arrange
    RayGizmo gizmo(nullptr, 0);
    gizmo.setRay(Ray(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1)),
                 java::Math::toRadians(90));
    gizmo.acquireSnapshot();
    Camera camera;
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);

    // Action
    Matrix4x4d arrow = gizmo.getRollIndicatorModelMatrix(&camera);
    Matrix4x4d fin = gizmo.getRollIndicatorTransformation(&camera);

    // Assert
    // The local +X of the fin is the local +Y of the arrow
    Vector3Dd finX = fin.multiply(Vector3Dd(1, 0, 0));
    Vector3Dd arrowY = arrow.multiply(Vector3Dd(0, 1, 0));
    EXPECT_NEAR(finX.x(), arrowY.x(), EPS);
    EXPECT_NEAR(finX.y(), arrowY.y(), EPS);
    EXPECT_NEAR(finX.z(), arrowY.z(), EPS);
}
