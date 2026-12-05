#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/render/TraceWorkspace.h"
#include "vsdk/toolkit/render/shaders/ShadowTransmittance.h"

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

TEST(ShadowTransmittanceTest, given_blockers_when_evaluating_then_opaqueStopsAndGlassFilters) {
    // 1. Arrange
    SimpleScene scene;
    SimpleMaterial opaque;
    scene.addBody(createSphere(Vector3Dd(0, 0, 3), glass(0.9)));
    scene.addBody(createSphere(Vector3Dd(0, 0, 6), glass(0.5)));
    scene.addBody(createSphere(Vector3Dd(0, 0, 20), opaque));
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    TraceWorkspace workspace;
    Ray shadowRay(Vector3Dd(0, 0, 0), Vector3Dd(0, 0, 1));

    // Action
    // One glass body before the light.
    const double value1 = ShadowTransmittance::evaluate(shadowRay, 4.5, bodies, &workspace, false);
    // Two glass bodies multiply their transmission coefficients.
    const double value2 = ShadowTransmittance::evaluate(shadowRay, 10.0, bodies, &workspace, false);
    // An opaque body stops the light.
    const double value3 = ShadowTransmittance::evaluate(shadowRay, 30.0, bodies, &workspace, false);
    // Bodies behind the light do not cast shadows.
    const double value4 = ShadowTransmittance::evaluate(shadowRay, 1.0, bodies, &workspace, false);

    // Assert
    EXPECT_DOUBLE_EQ(0.9, value1);
    EXPECT_DOUBLE_EQ(0.45, value2);
    EXPECT_DOUBLE_EQ(0.0, value3);
    EXPECT_DOUBLE_EQ(1.0, value4);
}
