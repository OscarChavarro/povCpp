#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/GeometryWorkspaceTestWorker.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(GeometryTest, DistinguishesUnsupportedMissAndInvalidInput) {
    // 1. Arrange
    Sphere sphere(1);
    const Geometry* geometry = &sphere;
    Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    GeometryQueryWorkspace workspace;
    RayHit& hit = workspace.hitResult();
    hit.reset(RayHit::DETAIL_POINT);
    RayBoundary firstBoundary;
    Torus unsupported(2,1);

    // Action
    const RayFirstHitStatus status1 =
        geometry->queryFirstHit(ray, RayCrossingQuery(1.25,2), &hit, &firstBoundary);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Hit, status1);
    EXPECT_EQ(&sphere, firstBoundary.geometry);
    EXPECT_DOUBLE_EQ(2, firstBoundary.t);
    EXPECT_FALSE(firstBoundary.normalReversed);
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(1, hit.point.x());
    EXPECT_TRUE(hit.isDetailAvailabilityKnown());
    EXPECT_EQ(static_cast<int>(RayHit::DETAIL_POINT), hit.getAvailableDetailMask());

    // Action
    const RayFirstHitStatus status2 =
        geometry->queryFirstHit(ray, RayCrossingQuery(1.25,1.75), &hit, &firstBoundary);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, status2);
    EXPECT_EQ(nullptr, firstBoundary.geometry);
    EXPECT_FALSE(hit.hasHitDistance());

    // Action
    const RayFirstHitStatus status3 = geometry->queryFirstHit(ray, RayCrossingQuery(2,1), &hit);
    ray.setDirection(Vector3Dd(0,0,0));
    const RayFirstHitStatus status4 = geometry->queryFirstHit(ray, RayCrossingQuery(0,3), &hit);
    ray.setDirection(Vector3Dd(1e300,0,0));
    const RayFirstHitStatus status5 = geometry->queryFirstHit(ray, RayCrossingQuery(0,3), &hit);
    const RayFirstHitStatus status6 = unsupported.queryFirstHit(ray, RayCrossingQuery(0,3), &hit);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, status3);
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, status4);
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, status5);
    EXPECT_EQ(RayFirstHitStatus::Unsupported, status6);
}

TEST(GeometryTest, WorkspaceAndExtensibleProvenanceAreIndependent) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody instance;
    instance.setGeometryReference(&sphere);
    GeometryQueryWorkspace workspace;
    Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    Matrix4x4d forward = Matrix4x4d().translation(1,2,3);
    Matrix4x4d inverse = Matrix4x4d().translation(-1,-2,-3);
    RayInstanceStep step(&instance, forward, inverse);
    RayInstanceStep recovered;

    // Action
    const RaySolidQueryStatus status =
        sphere.classifyRay(ray, RayCrossingQuery(0,3), workspace.solidResult());

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status);
    ASSERT_EQ(2L, workspace.solidResult().boundaries.size());

    // Action
    RaySolidBoundary& boundary = workspace.solidResult().boundaries.get(0);

    // Assert
    EXPECT_EQ(&sphere, boundary.geometry);
    EXPECT_EQ(-1, boundary.getProvenance().getSurfaceIndex());

    // Action
    const bool validIndexSet = boundary.getProvenance().setSurfaceIndex(7);
    const bool negativeIndexSet = boundary.getProvenance().setSurfaceIndex(-2);
    boundary.normalReversed = true;

    // Assert
    ASSERT_TRUE(validIndexSet);
    EXPECT_FALSE(negativeIndexSet);

    // Action / Assert
    for (int i = 0; i < 32; i++) ASSERT_TRUE(boundary.appendInstance(step));

    // Action
    const bool instanceAppended = boundary.appendInstance(RayInstanceStep());
    RaySolidBoundary copied(boundary);

    // Assert
    EXPECT_FALSE(instanceAppended);
    EXPECT_EQ(32L, boundary.getInstanceCount());

    // Action
    boundary.clearInstances();

    // Assert
    EXPECT_EQ(7, boundary.getProvenance().getSurfaceIndex());
    EXPECT_EQ(32L, copied.getInstanceCount());
    EXPECT_EQ(7, copied.getProvenance().getSurfaceIndex());
    EXPECT_TRUE(copied.normalReversed);
    ASSERT_TRUE(copied.getInstance(31, recovered));
    EXPECT_EQ(&instance, recovered.instance);
    EXPECT_DOUBLE_EQ(1, recovered.childToParent.multiply(Vector3Dd()).x());
    EXPECT_DOUBLE_EQ(0, recovered.parentToChild.multiply(recovered.childToParent.multiply(Vector3Dd())).x());
    EXPECT_FALSE(copied.getInstance(32, recovered));

    // Action
    workspace.clear();

    // Assert
    EXPECT_TRUE(workspace.solidResult().boundaries.isEmpty());
    EXPECT_EQ(GeometryBounds::Kind::Unsupported, workspace.boundsResult().getKind());
    EXPECT_FALSE(workspace.hitResult().hasHitDistance());
    EXPECT_EQ(32L, copied.getInstanceCount());
}

TEST(GeometryTest, SceneInstancePreservesAffineParameterAndProvenance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setPosition(Vector3Dd(10,0,0));
    body.setScale(Vector3Dd(-2,3,1));
    Ray ray = Ray::fromAffine(Vector3Dd(4,0,0), Vector3Dd(2,0,0));
    GeometryQueryWorkspace workspace;
    RayInstanceStep step;
    const Vector3Dd worldPoint = ray.getOrigin().add(ray.getDirection().multiply(2));

    // Action
    const RaySolidQueryStatus status1 =
        body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status1);
    ASSERT_EQ(2L, workspace.solidResult().boundaries.size());
    EXPECT_DOUBLE_EQ(2, workspace.solidResult().boundaries.get(0).t);
    EXPECT_DOUBLE_EQ(4, workspace.solidResult().boundaries.get(1).t);
    EXPECT_EQ(&sphere, workspace.solidResult().boundaries.get(0).geometry);
    ASSERT_TRUE(workspace.solidResult().boundaries.get(0).getInstance(0, step));
    EXPECT_EQ(&body, step.instance);
    const Vector3Dd localPoint = step.parentToChild.multiply(worldPoint);
    EXPECT_DOUBLE_EQ(1, localPoint.x());
    EXPECT_DOUBLE_EQ(worldPoint.x(), step.childToParent.multiply(localPoint).x());

    // Action
    body.setScale(Vector3Dd(0,3,1));
    const RaySolidQueryStatus status2 =
        body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, status2);
    EXPECT_TRUE(workspace.solidResult().boundaries.isEmpty());
}

TEST(GeometryTest, PointContainmentSeparatesBoundaryAndUnsupported) {
    // 1. Arrange
    Sphere sphere(1);
    const Geometry* geometry = &sphere;
    Sphere tiny(1e-300);
    Torus unsupported(2,1);

    // Action
    const GeometryContainment containment1 = geometry->classifyPoint(Vector3Dd(0,0,0), 0);
    const GeometryContainment containment2 = geometry->classifyPoint(Vector3Dd(1,0,0), 0);
    const GeometryContainment containment3 = geometry->classifyPoint(Vector3Dd(1.01,0,0), 0.02);
    const GeometryContainment containment4 = geometry->classifyPoint(Vector3Dd(2,0,0), 0);
    const GeometryContainment containment5 = geometry->classifyPoint(Vector3Dd(), -1);
    const GeometryContainment containment6 =
        geometry->classifyPoint(Vector3Dd(), java::Double::NaN);
    const GeometryContainment containment7 = geometry->classifyPoint(Vector3Dd(1e300,0,0), 0);
    const GeometryContainment containment8 = tiny.classifyPoint(Vector3Dd(2e-300,0,0), 0);
    const GeometryContainment containment9 = unsupported.classifyPoint(Vector3Dd(), 0);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Boundary, containment3);
    EXPECT_EQ(GeometryContainment::Outside, containment4);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment5);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment6);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment7);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment8);
    EXPECT_EQ(GeometryContainment::Unsupported, containment9);
}

TEST(GeometryTest, CrossingFailuresAreNotReportedAsMisses) {
    // 1. Arrange
    Sphere sphere(1);
    RayCrossingTestCollector crossings;
    Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(0,0,0));

    // Action
    const RayCrossingSupport support1 =
        sphere.emitRayCrossings(ray, RayCrossingQuery(0,3), crossings);
    ray.setDirection(Vector3Dd(1e300,0,0));
    const RayCrossingSupport support2 =
        sphere.emitRayCrossings(ray, RayCrossingQuery(0,3), crossings);

    // Assert
    EXPECT_EQ(RayCrossingSupport::InvalidInput, support1);
    EXPECT_EQ(RayCrossingSupport::Indeterminate, support2);
    EXPECT_TRUE(crossings.roots.isEmpty());
}

TEST(GeometryTest, ShearRoundTripPreservesTheRayParameter) {
    // 1. Arrange
    Sphere sphere(1);
    const Matrix4x4d shear = Matrix4x4d::identityMatrix().withVal(0,1,0.5);
    const Matrix4x4d inverse = Matrix4x4d::identityMatrix().withVal(0,1,-0.5);
    const Ray local = Ray::fromAffine(Vector3Dd(-3,0.5,0), Vector3Dd(2,0,0));
    const Ray world = Ray::fromAffine(shear.multiply(local.getOrigin()),
        shear.withoutTranslation().multiply(local.getDirection()));
    const Ray recovered = Ray::fromAffine(inverse.multiply(world.getOrigin()),
        inverse.withoutTranslation().multiply(world.getDirection()));
    RayHit localHit(RayHit::DETAIL_POINT, false);
    RayHit recoveredHit(RayHit::DETAIL_POINT, false);

    // Action
    const RayFirstHitStatus status1 = sphere.queryFirstHit(local, RayCrossingQuery(0,4), &localHit);
    const RayFirstHitStatus status2 =
        sphere.queryFirstHit(recovered, RayCrossingQuery(0,4), &recoveredHit);
    const Vector3Dd expected = shear.multiply(localHit.point);
    const Vector3Dd worldAtT = world.getOrigin().add(world.getDirection().multiply(recoveredHit.getHitDistance()));

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status1);
    ASSERT_EQ(RayFirstHitStatus::Hit, status2);
    EXPECT_DOUBLE_EQ(localHit.getHitDistance(), recoveredHit.getHitDistance());
    EXPECT_DOUBLE_EQ(expected.x(), worldAtT.x());
    EXPECT_DOUBLE_EQ(expected.y(), worldAtT.y());
}

TEST(GeometryTest, SurfaceEventsUseTheSameExtensibleProvenanceModel) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    RayCrossing event(1, &sphere, RayCrossingKind::Entering);
    RayInstanceStep step(&body, Matrix4x4d(), Matrix4x4d());
    RayInstanceStep restored;

    // Action
    const bool surfaceIndexSet = event.getProvenance().setSurfaceIndex(3);

    // Assert
    ASSERT_TRUE(surfaceIndexSet);

    // Action
    const bool instanceAppended = event.getProvenance().appendInstance(step);
    event.normalReversed = true;
    RayCrossing copy(event);

    // Assert
    ASSERT_TRUE(instanceAppended);
    EXPECT_TRUE(copy.normalReversed);

    // Action
    event.getProvenance().clear();

    // Assert
    EXPECT_EQ(-1, event.getProvenance().getSurfaceIndex());
    EXPECT_EQ(3, copy.getProvenance().getSurfaceIndex());
    EXPECT_EQ(1L, copy.getProvenance().getInstanceCount());
    ASSERT_TRUE(copy.getProvenance().getInstance(0, restored));
    EXPECT_EQ(&body, restored.instance);
}

TEST(GeometryTest, SeparateWorkerWorkspacesCanRunConcurrently) {
    // 1. Arrange
    Sphere sphere(1);
    GeometryWorkspaceTestWorker first(&sphere), second(&sphere);
    java::Thread firstThread(&first), secondThread(&second);
    firstThread.start(); secondThread.start();
    firstThread.join(); secondThread.join();

    // Action
    const bool passed1 = first.passed();

    // Assert
    EXPECT_TRUE(passed1);

    // Action
    const bool passed2 = second.passed();

    // Assert
    EXPECT_TRUE(passed2);

    // Action
    const RaySolidBoundary* boundaryStorage1 = first.boundaryStorage();

    // Assert
    EXPECT_NE(nullptr, boundaryStorage1);

    // Action
    const RaySolidBoundary* boundaryStorage2 = second.boundaryStorage();

    // Assert
    EXPECT_NE(nullptr, boundaryStorage2);

    // Action
    const RaySolidBoundary* boundaryStorage3 = first.boundaryStorage();
    const RaySolidBoundary* boundaryStorage4 = second.boundaryStorage();

    // Assert
    EXPECT_NE(boundaryStorage3, boundaryStorage4);
}

TEST(GeometryTest, NestedWorkspaceScratchIsStableAndRequiresLifoRelease) {
    // 1. Arrange
    GeometryQueryWorkspace workspace;
    java::ArrayList<RaySolidClassification*> acquired;

    // Action / Assert
    for (int i = 0; i < 32; i++) {
        RaySolidClassification* slot = workspace.acquireSolidScratch();
        ASSERT_NE(nullptr, slot);
        slot->insideSegments.add(true);
        acquired.add(slot);
    }

    // Action
    const bool released1 = workspace.releaseSolidScratch(acquired.get(0));

    // Assert
    EXPECT_FALSE(released1);
    EXPECT_TRUE(acquired.get(0)->insideSegments.get(0));

    // Action / Assert
    for (int i = 31; i >= 0; i--) ASSERT_TRUE(workspace.releaseSolidScratch(acquired.get(i)));

    // Action
    RaySolidClassification* reused = workspace.acquireSolidScratch();

    // Assert
    EXPECT_EQ(acquired.get(0), reused);
    EXPECT_TRUE(reused->insideSegments.isEmpty());

    // Action
    workspace.clear();
    const bool released2 = workspace.releaseSolidScratch(reused);
    RaySolidClassification* acquireSolidScratch = workspace.acquireSolidScratch();

    // Assert
    EXPECT_FALSE(released2);
    EXPECT_EQ(reused, acquireSolidScratch);
}

TEST(GeometryTest, SceneContainmentHasExplicitWorldTolerancePolicy) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setPosition(Vector3Dd(10,0,0));
    body.setScale(Vector3Dd(-2,3,1));
    GeometryQueryWorkspace workspace;
    Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(1,0,0));

    // Action
    const GeometryContainment containment1 = body.classifyPoint(Vector3Dd(10,0,0), 0);
    const GeometryContainment containment2 = body.classifyPoint(Vector3Dd(8,0,0), 0);
    const GeometryContainment containment3 = body.classifyPoint(Vector3Dd(8.05,0,0), 0.1);
    body.setScale(Vector3Dd(-2,-2,-2));
    const GeometryContainment containment4 = body.classifyPoint(Vector3Dd(7.95,0,0), 0.1);
    const GeometryContainment containment5 = body.classifyPoint(Vector3Dd(), -1);
    body.setScale(Vector3Dd(0,2,2));
    const GeometryContainment containment6 = body.classifyPoint(Vector3Dd(), 0);
    body.setScale(Vector3Dd(1e-12,2,2));
    const GeometryContainment containment7 = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus status1 =
        body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());
    body.setScale(Vector3Dd(java::Double::POSITIVE_INFINITY,2,2));
    const GeometryContainment containment8 = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus status2 =
        body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());
    body.setScale(Vector3Dd(1,1,1));
    body.setRotation(Matrix4x4d::identityMatrix().withVal(0,0,0));
    const GeometryContainment containment9 = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus status3 =
        body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());
    body.setRotation(Matrix4x4d::identityMatrix().withVal(0,1,0.5));
    const GeometryContainment containment10 = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus status4 =
        body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());
    body.setRotation(Matrix4x4d());
    body.setPosition(Vector3Dd(java::Double::POSITIVE_INFINITY,0,0));
    const GeometryContainment containment11 = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus status5 =
        body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());
    body.setPosition(Vector3Dd(1e308,0,0));
    body.setScale(Vector3Dd(1e-5,1,1));
    const GeometryContainment containment12 = body.classifyPoint(Vector3Dd(), 0);
    const RaySolidQueryStatus status6 =
        body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Boundary, containment3);
    EXPECT_EQ(GeometryContainment::Boundary, containment4);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment5);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment6);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment7);
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, status1);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment8);
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, status2);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment9);
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, status3);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment10);
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, status4);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment11);
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, status5);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment12);
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, status6);
}

TEST(GeometryTest, EllipsoidUsesWorldSpaceToleranceOnMultipleAxes) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody ellipsoid;
    ellipsoid.setGeometryReference(&sphere);
    ellipsoid.setPosition(Vector3Dd(10, 0, 0));
    ellipsoid.setScale(Vector3Dd(3, 2, 1));
    const double tolerance = 0.1;

    // Action
    const GeometryContainment containment1 =
        ellipsoid.classifyPoint(Vector3Dd(10, 0, 0), tolerance);
    const GeometryContainment containment2 =
        ellipsoid.classifyPoint(Vector3Dd(12.95, 0, 0), tolerance);
    const GeometryContainment containment3 =
        ellipsoid.classifyPoint(Vector3Dd(12.8, 0, 0), tolerance);
    const GeometryContainment containment4 =
        ellipsoid.classifyPoint(Vector3Dd(13.05, 0, 0), tolerance);
    const GeometryContainment containment5 =
        ellipsoid.classifyPoint(Vector3Dd(13.2, 0, 0), tolerance);
    const GeometryContainment containment6 =
        ellipsoid.classifyPoint(Vector3Dd(10, 0, 0.95), tolerance);
    const GeometryContainment containment7 =
        ellipsoid.classifyPoint(Vector3Dd(10, 0, 0.8), tolerance);
    const GeometryContainment containment8 =
        ellipsoid.classifyPoint(Vector3Dd(10, 0, 1.05), tolerance);
    const GeometryContainment containment9 =
        ellipsoid.classifyPoint(Vector3Dd(10, 0, 1.2), tolerance);
    const GeometryContainment containment10 =
        ellipsoid.classifyPointCertified(Vector3Dd(10, 0, 0), tolerance);
    const GeometryContainment containment11 =
        ellipsoid.classifyPointCertified(Vector3Dd(12.95, 0, 0), tolerance);
    const GeometryContainment containment12 =
        ellipsoid.classifyPointCertified(Vector3Dd(12.8, 0, 0), tolerance);
    const GeometryContainment containment13 =
        ellipsoid.classifyPointCertified(Vector3Dd(13.05, 0, 0), tolerance);
    const GeometryContainment containment14 =
        ellipsoid.classifyPointCertified(Vector3Dd(13.2, 0, 0), tolerance);
    const GeometryContainment containment15 =
        ellipsoid.classifyPointCertified(Vector3Dd(10, 0, 0.95), tolerance);
    const GeometryContainment containment16 =
        ellipsoid.classifyPointCertified(Vector3Dd(10, 0, 0.8), tolerance);
    const GeometryContainment containment17 =
        ellipsoid.classifyPointCertified(Vector3Dd(10, 0, 1.05), tolerance);
    const GeometryContainment containment18 =
        ellipsoid.classifyPointCertified(Vector3Dd(10, 0, 1.2), tolerance);
    // Exactly on the tolerance threshold, floating point comparisons must not
    // silently force either boundary or outside when the certificate is unsure.
    const GeometryContainment containment19 =
        ellipsoid.classifyPoint(Vector3Dd(13.1, 0, 0), tolerance);
    ellipsoid.setScale(Vector3Dd(-3, 2, 1));
    const GeometryContainment containment20 =
        ellipsoid.classifyPoint(Vector3Dd(13.05, 0, 0), tolerance);
    const GeometryContainment containment21 =
        ellipsoid.classifyPoint(Vector3Dd(13.2, 0, 0), tolerance);
    ellipsoid.setScale(Vector3Dd(0, 2, 1));
    const GeometryContainment containment22 =
        ellipsoid.classifyPoint(Vector3Dd(10, 0, 0), tolerance);
    ellipsoid.setScale(Vector3Dd(1e-12, 2, 1));
    const GeometryContainment containment23 =
        ellipsoid.classifyPoint(Vector3Dd(10, 0, 0), tolerance);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Inside, containment3);
    EXPECT_EQ(GeometryContainment::Boundary, containment4);
    EXPECT_EQ(GeometryContainment::Outside, containment5);
    EXPECT_EQ(GeometryContainment::Boundary, containment6);
    EXPECT_EQ(GeometryContainment::Inside, containment7);
    EXPECT_EQ(GeometryContainment::Boundary, containment8);
    EXPECT_EQ(GeometryContainment::Outside, containment9);
    EXPECT_EQ(GeometryContainment::Inside, containment10);
    EXPECT_EQ(GeometryContainment::Boundary, containment11);
    EXPECT_EQ(GeometryContainment::Inside, containment12);
    EXPECT_EQ(GeometryContainment::Boundary, containment13);
    EXPECT_EQ(GeometryContainment::Outside, containment14);
    EXPECT_EQ(GeometryContainment::Boundary, containment15);
    EXPECT_EQ(GeometryContainment::Inside, containment16);
    EXPECT_EQ(GeometryContainment::Boundary, containment17);
    EXPECT_EQ(GeometryContainment::Outside, containment18);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment19);
    EXPECT_EQ(GeometryContainment::Boundary, containment20);
    EXPECT_EQ(GeometryContainment::Outside, containment21);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment22);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment23);
}

TEST(GeometryTest, ShearedEllipsoidUsesWorldSpaceNormalDistance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody ellipsoid;
    ellipsoid.setGeometryReference(&sphere);
    const Matrix4x4d forward = Matrix4x4d().translation(3, 0, 0).multiply(
        Matrix4x4d::identityMatrix().withVal(0, 1, 0.5)).multiply(Matrix4x4d().scale(2, 1, 1));
    const Matrix4x4d inverse = Matrix4x4d().scale(0.5, 1, 1).multiply(
        Matrix4x4d::identityMatrix().withVal(0, 1, -0.5)).multiply(Matrix4x4d().translation(-3, 0, 0));
    ASSERT_EQ(AffinePlacementStatus::Valid, ellipsoid.setAffinePlacement(forward, inverse));

    // Action
    // At the transformed local point (0, 1, 0), the world normal is (0, 1, 0).
    const GeometryContainment containment1 = ellipsoid.classifyPoint(Vector3Dd(3.5, 1.05, 0), 0.1);
    const GeometryContainment containment2 = ellipsoid.classifyPoint(Vector3Dd(3.5, 1.2, 0), 0.1);
    const GeometryContainment containment3 = ellipsoid.classifyPoint(Vector3Dd(3.5, 0.95, 0), 0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary, containment1);
    EXPECT_EQ(GeometryContainment::Outside, containment2);
    EXPECT_EQ(GeometryContainment::Boundary, containment3);
}

TEST(GeometryTest, EllipsoidObliqueNormalUsesAWorldSpaceWitness) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody ellipsoid;
    ellipsoid.setGeometryReference(&sphere);
    ellipsoid.setScale(Vector3Dd(3,2,1));
    // (1.8, 1.6, 0) lies on the surface; (1, 2, 0)/sqrt(5) is its
    // outward unit normal. Both offsets have an explicit surface witness.
    const double nx = 1.0 / java::Math::sqrt(5.0);
    const double ny = 2.0 * nx;

    // Action
    const GeometryContainment containment1 =
        ellipsoid.classifyPoint(Vector3Dd(1.8 + 0.095*nx, 1.6 + 0.095*ny, 0), 0.1);
    const GeometryContainment containment2 =
        ellipsoid.classifyPoint(Vector3Dd(1.8 - 0.095*nx, 1.6 - 0.095*ny, 0), 0.1);
    const GeometryContainment containment3 =
        ellipsoid.classifyPoint(Vector3Dd(1.8 + 0.101*nx, 1.6 + 0.101*ny, 0), 0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Outside, containment3);
}

TEST(GeometryTest, EllipsoidInteriorNearToleranceIsNotBoundary) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setScale(Vector3Dd(3,2,1));

    // Action
    // For x > 3 - 1/3 the nearest surface point lies at (3,0,0),
    // so this interior point is 0.2 world units from the surface.
    const GeometryContainment containment1 = body.classifyPointCertified(Vector3Dd(2.8,0,0), 0.19);
    const GeometryContainment containment2 = body.classifyPoint(Vector3Dd(2.8,0,0), 0.19);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Inside, containment2);
}

TEST(GeometryTest, EllipsoidCenterCanReachBoundaryWithPositiveTolerance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setScale(Vector3Dd(3,2,1));

    // Action
    const GeometryContainment containment1 = body.classifyPoint(Vector3Dd(),0.9);
    const GeometryContainment containment2 = body.classifyPointCertified(Vector3Dd(),1.1);
    const GeometryContainment containment3 = body.classifyPoint(Vector3Dd(),1.1);
    const GeometryContainment containment4 = body.classifyPointCertified(Vector3Dd(),1.0);
    const GeometryContainment containment5 = body.classifyPoint(Vector3Dd(),1.0);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,containment1);
    EXPECT_EQ(GeometryContainment::Boundary,containment2);
    EXPECT_EQ(GeometryContainment::Boundary,containment3);
    EXPECT_EQ(GeometryContainment::Indeterminate,containment4);
    EXPECT_EQ(GeometryContainment::Indeterminate,containment5);
}

TEST(GeometryTest, ExtremeAffineEllipsoidCertifiesBoundaryWhenPossible) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward=Matrix4x4d().scale(1e-12,1,1);
    const Matrix4x4d inverse=Matrix4x4d().scale(1e12,1,1);
    ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));

    // Action
    const GeometryContainment containment1 = body.classifyPoint(Vector3Dd(),1e-15);
    const GeometryContainment containment2 =
        body.classifyPointCertified(Vector3Dd(1.05e-12,0,0),1e-13);
    const GeometryContainment containment3 = body.classifyPoint(Vector3Dd(1.05e-12,0,0),1e-13);
    const GeometryContainment containment4 = body.classifyPoint(Vector3Dd(),0);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,containment1);
    EXPECT_EQ(GeometryContainment::Boundary,containment2);
    EXPECT_EQ(GeometryContainment::Boundary,containment3);
    EXPECT_EQ(GeometryContainment::Inside,containment4);
}

TEST(GeometryTest, AffineEllipsoidAgreesWithIndependentSurfaceGrid) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward = Matrix4x4d::identityMatrix().withVal(0,0,2).withVal(0,1,0.5);
    const Matrix4x4d inverse = Matrix4x4d::identityMatrix().withVal(0,0,0.5).withVal(0,1,-0.25);
    ASSERT_EQ(AffinePlacementStatus::Valid, body.setAffinePlacement(forward,inverse));
    const Vector3Dd points[] = {Vector3Dd(0,0,0), Vector3Dd(1.1,0.2,0.1),
        Vector3Dd(2.4,0.3,0.2), Vector3Dd(-1.8,0.9,0.4), Vector3Dd(0.5,-0.3,1.4)};
    int definite=0;

    // Action / Assert
    for (int index=0;index<5;++index) {
        double sampled=java::Double::MAX_VALUE;
        for (int latitude=0;latitude<=180;++latitude) {
            const double theta=java::Math::PI*latitude/180;
            for (int longitude=0;longitude<360;++longitude) {
                const double phi=2*java::Math::PI*longitude/360;
                const Vector3Dd u(java::Math::sin(theta)*java::Math::cos(phi),
                    java::Math::sin(theta)*java::Math::sin(phi),java::Math::cos(theta));
                const double distance=forward.multiply(u).subtract(points[index]).length();
                if (distance<sampled) sampled=distance;
            }
        }
        // Every surface point is within 0.05 world units of a grid point:
        // ||A||_F < 2.6, and the sum of half angular steps is pi/180.
        const double errorBound=0.05;
        const GeometryContainment nearResult=body.classifyPoint(points[index],sampled+errorBound);
        EXPECT_TRUE(nearResult==GeometryContainment::Boundary || nearResult==GeometryContainment::Indeterminate);
        if (nearResult==GeometryContainment::Boundary) ++definite;
        if (sampled>2*errorBound) {
            const GeometryContainment side=body.classifyPoint(points[index],0);
            const GeometryContainment farResult=body.classifyPoint(points[index],sampled-2*errorBound);
            EXPECT_TRUE(farResult==side || farResult==GeometryContainment::Indeterminate);
            if (farResult==side) ++definite;
        }
    }

    // Assert
    EXPECT_GE(definite,5);
}

TEST(GeometryTest, SurfaceGridChecksReflectionsShearAndScaleRanges) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d rotation = Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1)
        .withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d inverseRotation = Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,1)
        .withVal(1,0,-1).withVal(1,1,0);
    const Matrix4x4d shear = Matrix4x4d::identityMatrix().withVal(0,1,0.5).withVal(1,2,-0.3);
    const Matrix4x4d inverseShear = Matrix4x4d::identityMatrix().withVal(0,1,-0.5)
        .withVal(1,2,0.3).withVal(0,2,-0.15);
    const Vector3Dd localPoints[] = {Vector3Dd(), Vector3Dd(0.6,0.2,0.1),
        Vector3Dd(1.2,0.4,0.3), Vector3Dd(-0.8,0.9,0.4), Vector3Dd(0.2,-0.4,1.4)};
    const double scales[] = {0.01,1,100};
    int definite=0;

    // Action / Assert
    for (int mode=0; mode<3; ++mode) {
        const double factor=scales[mode];
        const Matrix4x4d forward=Matrix4x4d().translation(4,-3,2).multiply(rotation).multiply(shear)
            .multiply(Matrix4x4d().scale(-2*factor,factor,0.7*factor));
        const Matrix4x4d inverse=Matrix4x4d().scale(-0.5/factor,1/factor,1/(0.7*factor))
            .multiply(inverseShear).multiply(inverseRotation).multiply(Matrix4x4d().translation(-4,3,-2));
        ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
        // ||A||_F < 3*factor; angular grid half-step sum is pi/180.
        const double errorBound=0.055*factor;
        for (int index=0; index<5; ++index) {
            const Vector3Dd point=forward.multiply(localPoints[index]);
            double sampled=java::Double::MAX_VALUE;
            for (int latitude=0; latitude<=180; ++latitude) {
                const double theta=java::Math::PI*latitude/180;
                for (int longitude=0; longitude<360; ++longitude) {
                    const double phi=2*java::Math::PI*longitude/360;
                    const Vector3Dd unit(java::Math::sin(theta)*java::Math::cos(phi),
                        java::Math::sin(theta)*java::Math::sin(phi),java::Math::cos(theta));
                    const double distance=forward.multiply(unit).subtract(point).length();
                    if (distance<sampled) sampled=distance;
                }
            }
            const GeometryContainment nearResult=body.classifyPoint(point,sampled+errorBound);
            EXPECT_TRUE(nearResult==GeometryContainment::Boundary || nearResult==GeometryContainment::Indeterminate);
            if (nearResult==GeometryContainment::Boundary) ++definite;
            if (sampled>2*errorBound) {
                const GeometryContainment side=localPoints[index].dotProduct(localPoints[index])<1
                    ? GeometryContainment::Inside : GeometryContainment::Outside;
                const GeometryContainment farResult=body.classifyPoint(point,sampled-2*errorBound);
                EXPECT_TRUE(farResult==side || farResult==GeometryContainment::Indeterminate);
                if (farResult==side) ++definite;
            }
        }
    }

    // Assert
    EXPECT_GE(definite,15);
}

TEST(GeometryTest, ShearedEllipsoidObliqueNormalHasWorldDistance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward = Matrix4x4d::identityMatrix().withVal(0,0,2).withVal(0,1,0.5);
    const Matrix4x4d inverse = Matrix4x4d::identityMatrix().withVal(0,0,0.5).withVal(0,1,-0.25);
    ASSERT_EQ(AffinePlacementStatus::Valid, body.setAffinePlacement(forward, inverse));
    // The transformed point of (0.6, 0.8, 0) has normal proportional to (0.3, 0.65, 0).
    const double length = java::Math::sqrt(0.3*0.3 + 0.65*0.65);
    const double nx = 0.3 / length, ny = 0.65 / length;

    // Action
    const GeometryContainment containment1 =
        body.classifyPoint(Vector3Dd(1.6+0.09*nx,0.8+0.09*ny,0),0.1);
    const GeometryContainment containment2 =
        body.classifyPoint(Vector3Dd(1.6-0.09*nx,0.8-0.09*ny,0),0.1);
    const GeometryContainment containment3 =
        body.classifyPoint(Vector3Dd(1.6+0.11*nx,0.8+0.11*ny,0),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Outside, containment3);
}

TEST(GeometryTest, ExteriorNearBandUsesImprovedSupportingPlane) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward=Matrix4x4d::identityMatrix().withVal(0,0,3).withVal(0,1,0.8);
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,0,1.0/3).withVal(0,1,-0.8/3);
    ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
    // Transform the unit-sphere point (0.6, 0.8, 0). Convexity makes the
    // outward normal offset its exact distance to the transformed surface.
    const Vector3Dd surface=forward.multiply(Vector3Dd(0.6,0.8,0));
    const Vector3Dd normal(0.2,0.64,0);
    const Vector3Dd unit=normal.multiply(1.0/normal.length());

    // Action
    const GeometryContainment containment1 =
        body.classifyPointCertified(surface.add(unit.multiply(0.1001)),0.1);
    const GeometryContainment containment2 =
        body.classifyPoint(surface.add(unit.multiply(0.1001)),0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,containment1);
    EXPECT_EQ(GeometryContainment::Outside,containment2);
}

TEST(GeometryTest, ShearedEllipsoidNormalOffsetsBracketTolerance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Matrix4x4d forward=Matrix4x4d::identityMatrix().withVal(0,0,3).withVal(0,1,0.8);
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,0,1.0/3).withVal(0,1,-0.8/3);
    ASSERT_EQ(AffinePlacementStatus::Valid,body.setAffinePlacement(forward,inverse));
    const Vector3Dd source[] = {Vector3Dd(0.6,0.8,0),Vector3Dd(-0.8,0.6,0),
        Vector3Dd(0,0.6,0.8),Vector3Dd(0.6,0,0.8),Vector3Dd(-0.6,-0.8,0)};
    int definite=0;

    // Action / Assert
    for (int i=0;i<5;++i) {
        const Vector3Dd p=forward.multiply(source[i]);
        const Vector3Dd n(source[i].x()/3,source[i].y()-0.8*source[i].x()/3,source[i].z());
        const Vector3Dd u=n.multiply(1.0/n.length());
        // Every outward normal ray of a convex ellipsoid has an exact
        // distance equal to its offset from the chosen surface point.
        const GeometryContainment outside=body.classifyPoint(p.add(u.multiply(0.1001)),0.1);
        EXPECT_TRUE(outside==GeometryContainment::Outside || outside==GeometryContainment::Indeterminate);
        if (outside==GeometryContainment::Outside) ++definite;
        const GeometryContainment near=body.classifyPoint(p.add(u.multiply(0.0999)),0.1);
        EXPECT_TRUE(near==GeometryContainment::Boundary || near==GeometryContainment::Indeterminate);
        if (near==GeometryContainment::Boundary) ++definite;
    }

    // Assert
    EXPECT_GE(definite,5);
}

TEST(GeometryTest, RotatedReflectedEllipsoidUsesWorldTolerance) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody ellipsoid;
    ellipsoid.setGeometryReference(&sphere);
    const Matrix4x4d rotation = Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1)
        .withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d inverseRotation = Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,1)
        .withVal(1,0,-1).withVal(1,1,0);
    const Matrix4x4d forward = rotation.multiply(Matrix4x4d().scale(-3,2,1));
    const Matrix4x4d inverse = Matrix4x4d().scale(-1.0/3,0.5,1).multiply(inverseRotation);
    ASSERT_EQ(AffinePlacementStatus::Valid, ellipsoid.setAffinePlacement(forward, inverse));

    // Action
    const GeometryContainment containment1 = ellipsoid.classifyPoint(Vector3Dd(), 0.1);
    const GeometryContainment containment2 = ellipsoid.classifyPoint(Vector3Dd(0,3.05,0), 0.1);
    const GeometryContainment containment3 = ellipsoid.classifyPoint(Vector3Dd(0,3.2,0), 0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Outside, containment3);
}

TEST(GeometryTest, OpenSurfaceDoesNotAcquireFictitiousSolidInterior) {
    // 1. Arrange
    InfinitePlane plane(1,0,0,0);
    const Ray ray = Ray::fromAffine(Vector3Dd(-2,0,0), Vector3Dd(1,0,0));
    RayHit legacy(RayHit::DETAIL_NONE, false);
    GeometryQueryWorkspace workspace;

    // Action
    const bool intersects = plane.doIntersectionFirstHit(ray, &legacy);
    const RayFirstHitStatus status1 =
        plane.queryFirstHit(ray, RayCrossingQuery(0,4), &workspace.hitResult());
    const RaySolidQueryStatus status2 =
        plane.classifyRay(ray, RayCrossingQuery(0,4), workspace.solidResult());

    // Assert
    EXPECT_TRUE(intersects);
    EXPECT_EQ(RayFirstHitStatus::Hit, status1);
    EXPECT_EQ(RaySolidQueryStatus::Unsupported, status2);
    EXPECT_TRUE(workspace.solidResult().insideSegments.isEmpty());
}

TEST(GeometryTest, SmallSphereNormalIsUnitAndZeroNormalUnavailable) {
    // 1. Arrange
    Sphere sphere(1e-4);
    Ray ray = Ray::fromAffine(Vector3Dd(0,0,3e-4), Vector3Dd(0,0,-1));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL);
    Sphere unit(1);
    Ray center = Ray::fromAffine(Vector3Dd(), Vector3Dd(1,0,0));

    // Action
    const RayFirstHitStatus status = sphere.queryFirstHit(ray, RayCrossingQuery(0,1), &hit);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status);
    EXPECT_NEAR(1, hit.normal.z(), 1e-12);
    EXPECT_EQ(static_cast<int>(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL), hit.getAvailableDetailMask());

    // Action
    hit.reset(RayHit::DETAIL_NORMAL);
    unit.doExtraInformation(center, 0, &hit);

    // Assert
    EXPECT_TRUE(hit.isDetailAvailabilityKnown());
    EXPECT_EQ(0, hit.getAvailableDetailMask() & RayHit::DETAIL_NORMAL);
}
