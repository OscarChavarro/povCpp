#include "environment/intersection/surface/BoxIntersector.h"
#include "environment/intersection/surface/PlaneIntersector.h"
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include "environment/scene/PovrayBody.h"
#include "environment/scene/RayCastingComposite.h"
#include "environment/scene/constructiveSolidGeometry/ConstructiveSolidGeometry.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilter.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRaySurfaceEvents.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"
#include "environment/intersection/ProjectedTriangleTraversal.h"
#include "environment/intersection/ray/RayCastingQueryAdapter.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "environment/intersection/ProjectedTriangleTraversal.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "java/lang/UnsupportedOperationException.h"
#include "java/lang/IllegalArgumentException.h"
#include "TestSlabGeometry.h"
#include "TestCrossingCollector.h"

/// A geometry that does not tell its bounds, as the ones that do not override `getBounds`
class TorusWithoutBounds : public Torus {
  public:
    TorusWithoutBounds() : Torus(2, 1) {}
    void getBounds(GeometryBounds &result) const override { result.setUnsupported(); }
};

int main() {
    java::ArrayList<PovrayBody*> bindingRegions;
    PovrayBody slab(new TestSlabGeometry(), nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    const Ray slabRay = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(1,0,0));
    PovrayBody sharedQuadric(new QuadricSurface(Vector3Dd(1,1,1), Vector3Dd(), Vector3Dd(), -1),
        nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    GeometryBounds sharedQuadricBounds;
    sharedQuadric.getSurfaceBounds(sharedQuadricBounds);
    const AxisAlignedBoundingBox sharedQuadricBox = sharedQuadric.getAABB();
    if (sharedQuadricBounds.getKind() != GeometryBounds::Kind::Finite ||
        sharedQuadricBounds.getMinimum().x() != -1 || sharedQuadricBox.getMin().x() != -1 ||
        sharedQuadricBounds.getMaximum().x() != 1 || sharedQuadricBox.getMax().x() != 1) return 115;
    RaySolidClassification quadricSegments;
    if (dynamic_cast<const QuadricSurface*>(sharedQuadric.getSurface()) == nullptr ||
        sharedQuadric.classifyRay(slabRay, RayCrossingQuery(0,10), quadricSegments) != RaySolidQueryStatus::Supported ||
        quadricSegments.getBoundaries().size() != 2 ||
        quadricSegments.getBoundaries().get(0).getGeometry() != sharedQuadric.getSurface() ||
        quadricSegments.getBoundaries().get(0).getT() != 2 || quadricSegments.getBoundaries().get(1).getT() != 4) return 113;
    sharedQuadric.invert();
    sharedQuadric.getSurfaceBounds(sharedQuadricBounds);
    if (sharedQuadricBounds.getKind() != GeometryBounds::Kind::Unbounded) return 116;
    java::ArrayList<PovrayBody*> stateRegions;
    PovrayBody cachedQuadricBody(new QuadricSurface(Vector3Dd(1,1,1), Vector3Dd(), Vector3Dd(), -1),
        nullptr, nullptr, nullptr, false, stateRegions, stateRegions);
    cachedQuadricBody.getSurfaceIntersectionState()->setViewpointCached(true);
    cachedQuadricBody.invert();
    if (cachedQuadricBody.getSurfaceIntersectionState()->isViewpointCached() ||
        cachedQuadricBody.isSurfaceInverted() ||
        !cachedQuadricBody.getSurfaceIntersectionState()->hasNonZeroSquareTerm() ||
        sharedQuadric.classifyPoint(Vector3Dd(),0) != GeometryContainment::Outside ||
        sharedQuadric.classifyRay(slabRay, RayCrossingQuery(0,10), quadricSegments) != RaySolidQueryStatus::Supported ||
        !quadricSegments.getInsideSegments().get(0) || quadricSegments.getInsideSegments().get(1) ||
        !quadricSegments.getInsideSegments().get(2)) return 114;
    PovrayBody* slabGeometry = &slab;
    TestCrossingCollector slabCrossings;
    if (slabGeometry->emitRayCrossings(slabRay, RayCrossingQuery(0,10), slabCrossings) !=
            RayCrossingSupport::Supported || slabCrossings.hits.size() != 2 ||
        slabCrossings.hits.get(0)->getT() != 2 || slabCrossings.hits.get(1)->getT() != 4 ||
        slabCrossings.hits.get(0)->getGeometry() != slab.getSurface()) return 29;
    RayCastingQueryAdapter slabContext(slabRay);
    IntersectionCandidate slabHit;
    if (!slab.doIntersectionFirstHitViaCrossings(&slabContext.ray, slabHit) ||
        slabHit.getIntersection().getT() != 2 ||
        slab.doContainmentTest(Vector3Dd(0,0,0), 0) != Geometry::INSIDE) return 30;
    RayHit slabDetail(RayHit::DETAIL_NORMAL, false);
    if (!slabGeometry->doIntersectionFirstHit(slabRay, &slabDetail) ||
        slabDetail.getNormal().x() != -1) return 31;
    PovrayBody slabCopy(slab);
    if (slabCopy.getSurface() == slab.getSurface()) return 32;
    PovrayBody slabBody(new TestSlabGeometry(), nullptr, nullptr, nullptr,
        false, stateRegions, stateRegions);
    slabBody.invert();
    if (!slabBody.isSurfaceInverted() ||
        slabBody.doContainmentTest(Vector3Dd(0,0,0), 0) != Geometry::OUTSIDE) return 33;
    const Matrix4x4d outerColumn = Matrix4x4d().translation(3,0,0).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,0.5));
    const Matrix4x4d outerInverse = Matrix4x4d::identityMatrix().withVal(0,1,-0.5).multiply(
        Matrix4x4d().translation(-3,0,0));
    java::ArrayList<PovrayBody*> affineRegions;
    Sphere* affineSphere = new Sphere(1);
    PovrayBody affineBody(affineSphere, nullptr, nullptr, nullptr, false, affineRegions, affineRegions,
        new Matrix4x4d(outerColumn.transpose()), new Matrix4x4d(outerInverse.transpose()),
        new Matrix4x4d(Matrix4x4d().scale(2,1,1).transpose()),
        new Matrix4x4d(Matrix4x4d().scale(0.5,1,1).transpose()));
    Matrix4x4d placement, inversePlacement;
    if (affineBody.queryAffinePlacement(placement,inversePlacement) != AffinePlacementStatus::Valid) return 122;
    const Vector3Dd localOrigin(-3,0.5,0), localDirection(2,0,0);
    const Ray affineRay=Ray::fromAffine(placement.multiply(localOrigin),
        placement.withoutTranslation().multiply(localDirection));
    RaySolidClassification affineSegments;
    const double expectedOffset=java::Math::sqrt(0.75);
    if (affineBody.classifyRay(affineRay,RayCrossingQuery(0,10),affineSegments) != RaySolidQueryStatus::Supported ||
        affineSegments.getBoundaries().size()!=2 ||
        java::Math::abs(affineSegments.getBoundaries().get(0).getT()-(3-expectedOffset)/2)>1e-10 ||
        java::Math::abs(affineSegments.getBoundaries().get(1).getT()-(3+expectedOffset)/2)>1e-10 ||
        affineSegments.getBoundaries().get(0).getGeometry() != affineSphere ||
        affineSegments.getBoundaries().get(0).getInstanceCount()!=1 ||
        affineBody.classifyPoint(placement.multiply(Vector3Dd()),0) != GeometryContainment::Inside ||
        affineBody.classifyPoint(placement.multiply(Vector3Dd()),0.1) != GeometryContainment::Inside) return 123;
    TestCrossingCollector affineEvents;
    if (affineBody.emitRayCrossings(affineRay,RayCrossingQuery(0,10),affineEvents) != RayCrossingSupport::Supported ||
        affineEvents.hits.size()!=2 || affineEvents.hits.get(0)->getGeometry() != affineSphere ||
        affineEvents.hits.get(0)->getInstanceCount()!=1 || affineEvents.hits.get(0)->getBody() != &affineBody ||
        affineEvents.hits.get(0)->getKind() != RayCrossing::Kind::Entering ||
        java::Math::abs(affineEvents.hits.get(0)->getT()-(3-expectedOffset)/2)>1e-10) return 127;
    affineBody.invert();
    if (affineBody.classifyRay(affineRay,RayCrossingQuery(0,10),affineSegments) != RaySolidQueryStatus::Supported ||
        !affineSegments.getInsideSegments().get(0) || affineSegments.getInsideSegments().get(1) ||
        !affineSegments.getInsideSegments().get(2) || !affineSegments.getBoundaries().get(0).isNormalReversed() ||
        affineBody.classifyPoint(placement.multiply(Vector3Dd()),0) != GeometryContainment::Outside ||
        affineBody.classifyPoint(placement.multiply(Vector3Dd()),0.1) != GeometryContainment::Outside) return 124;
    TestCrossingCollector invertedAffineEvents;
    if (affineBody.emitRayCrossings(affineRay,RayCrossingQuery(0,10),invertedAffineEvents) != RayCrossingSupport::Supported ||
        invertedAffineEvents.hits.size()!=2 || !invertedAffineEvents.hits.get(0)->isNormalReversed() ||
        invertedAffineEvents.hits.get(0)->getKind() != RayCrossing::Kind::Leaving) return 128;
    const Matrix4x4d editedForward = Matrix4x4d().translation(-2,1,0).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,0.25)).multiply(Matrix4x4d().scale(2,1,1));
    const Matrix4x4d editedInverse = Matrix4x4d().scale(0.5,1,1).multiply(
        Matrix4x4d::identityMatrix().withVal(0,1,-0.25)).multiply(Matrix4x4d().translation(2,-1,0));
    if (affineBody.setAffinePlacement(editedForward,editedInverse) != AffinePlacementStatus::Valid ||
        !affineBody.hasArbitraryAffineTransform() ||
        affineBody.queryAffinePlacement(placement,inversePlacement) != AffinePlacementStatus::Valid ||
        !placement.epsilonEquals(editedForward,1e-12) ||
        affineBody.getAffinePlacement().multiply(Vector3Dd()).x() != -2) return 131;
    if (affineBody.setAffinePlacement(Matrix4x4d().scale(0,1,1),Matrix4x4d()) != AffinePlacementStatus::Invalid ||
        !affineBody.getAffinePlacement().epsilonEquals(editedForward,1e-12)) return 132;
    affineBody.resetAffinePlacement();
    if (!affineBody.getAffinePlacement().epsilonEquals(Matrix4x4d(),1e-12)) return 133;
    PovrayBody singularBody(new Sphere(1), nullptr, nullptr, nullptr,
        false, affineRegions, affineRegions, new Matrix4x4d(Matrix4x4d().scale(0,1,1)),
        new Matrix4x4d(Matrix4x4d()));
    if (singularBody.classifyRay(affineRay,RayCrossingQuery(0,10),affineSegments) != RaySolidQueryStatus::InvalidInput ||
        singularBody.classifyPoint(Vector3Dd(),0) != GeometryContainment::InvalidInput) return 125;
    PovrayBody inconsistentBody(new Sphere(1), nullptr, nullptr, nullptr,
        false, affineRegions, affineRegions, new Matrix4x4d(Matrix4x4d().scale(2,1,1)),
        new Matrix4x4d(Matrix4x4d()));
    if (inconsistentBody.classifyRay(affineRay,RayCrossingQuery(0,10),affineSegments) != RaySolidQueryStatus::Indeterminate ||
        inconsistentBody.classifyPoint(Vector3Dd(),0) != GeometryContainment::Indeterminate) return 126;
    PovrayBody nativeBox(new Box(2,2,2), nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    GeometryBounds boxLocalBounds;
    nativeBox.getSurfaceBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Finite ||
        boxLocalBounds.getMinimum().x() != -1 || boxLocalBounds.getMaximum().x() != 1) return 95;
    PovrayBody inverseBounds(new Sphere(1), nullptr, nullptr, nullptr,
        false, stateRegions, stateRegions);
    inverseBounds.invert();
    inverseBounds.getSurfaceBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Unbounded) return 96;
    inverseBounds.getWorldBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Unbounded) return 96;
    const Matrix4x4d shear = Matrix4x4d::identityMatrix().withVal(1,0,2).withVal(3,0,10);
    const Matrix4x4d shearPlacement = shear.transpose();
    const AxisAlignedBoundingBox placed = AxisAlignedBoundingBox::fromTransformedCorners(
        Vector3Dd(-1,-1,-1), Vector3Dd(1,1,1), &shearPlacement);
    if (placed.getMin().x() != 7 || placed.getMax().x() != 13 ||
        placed.getMin().y() != -1 || placed.getMax().y() != 1) return 97;
    const Matrix4x4d invalidPlacement = shear.withVal(0,3,1).transpose();
    if (!AxisAlignedBoundingBox::fromTransformedCorners(
        Vector3Dd(-1,-1,-1), Vector3Dd(1,1,1), &invalidPlacement).isUnbounded()) return 98;
    java::ArrayList<PovrayBody*> noRegions;
    PovrayBody placedBody(new Sphere(2), nullptr, nullptr,
        nullptr, false, noRegions, noRegions);
    { Vector3Dd offset(5,0,0); placedBody.translateOwnerOnly(&offset); }
    placedBody.getWorldBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Finite ||
        boxLocalBounds.getMinimum().x() != 3 || boxLocalBounds.getMaximum().x() != 7) return 99;
    Vector3Dd geometryScale(2,1,1);
    placedBody.scaleGeometryLayer(&geometryScale);
    placedBody.getWorldBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Finite ||
        boxLocalBounds.getMinimum().x() != 1 || boxLocalBounds.getMaximum().x() != 9 ||
        placedBody.getAffinePlacement().multiply(Vector3Dd(1,0,0)).x() != 7) return 100;
    const AxisAlignedBoundingBox placedCulling = placedBody.getAABB();
    if (placedCulling.getMin().x() != boxLocalBounds.getMinimum().x() ||
        placedCulling.getMax().x() != boxLocalBounds.getMaximum().x()) return 101;
    java::ArrayList<PovrayBody*> compositeChildren;
    compositeChildren.add(new PovrayBody(new Sphere(1),
        nullptr, nullptr, nullptr, false, noRegions, noRegions));
    PovrayBody* shiftedChild = new PovrayBody(new Sphere(2),
        nullptr, nullptr, nullptr, false, noRegions, noRegions);
    { Vector3Dd offset(4,0,0); shiftedChild->translateOwnerOnly(&offset); }
    compositeChildren.add(shiftedChild);
    RayCastingComposite composite(nullptr, nullptr, nullptr, nullptr, false,
        noRegions, noRegions, compositeChildren);
    { Vector3Dd offset(10,0,0); composite.translateOwnerOnly(&offset); }
    composite.getWorldBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Finite ||
        boxLocalBounds.getMinimum().x() != 9 || boxLocalBounds.getMaximum().x() != 16) return 102;
    composite.getSimpleBodies().add(new PovrayBody(new TestSlabGeometry(),
        nullptr, nullptr, nullptr, false, noRegions, noRegions));
    composite.getWorldBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Unbounded) return 103;
    composite.getSimpleBodies().add(new PovrayBody(new TorusWithoutBounds(),
        nullptr, nullptr, nullptr, false, noRegions, noRegions));
    composite.getWorldBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Unsupported) return 104;
    java::ArrayList<PovrayBody*> nestedChildren;
    nestedChildren.add(new PovrayBody(new Sphere(1),
        nullptr, nullptr, nullptr, false, noRegions, noRegions));
    RayCastingComposite* nested = new RayCastingComposite(nullptr, nullptr, nullptr, nullptr,
        false, noRegions, noRegions, nestedChildren);
    { Vector3Dd offset(2,0,0); nested->translateOwnerOnly(&offset); }
    java::ArrayList<PovrayBody*> outerChildren;
    outerChildren.add(nested);
    RayCastingComposite outerComposite(nullptr, nullptr, nullptr, nullptr, false,
        noRegions, noRegions, outerChildren);
    { Vector3Dd offset(5,0,0); outerComposite.translateOwnerOnly(&offset); }
    outerComposite.getWorldBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Finite ||
        boxLocalBounds.getMinimum().x() != 6 || boxLocalBounds.getMaximum().x() != 8) return 105;
    TestCrossingCollector boxCrossings;
    if (nativeBox.emitRayCrossings(
            slabRay, RayCrossingQuery(0,10), boxCrossings) != RayCrossingSupport::Supported ||
        boxCrossings.hits.size() != 2 || boxCrossings.hits.get(0)->getT() != 2 ||
        boxCrossings.hits.get(1)->getT() != 4 ||
        boxCrossings.hits.get(0)->getGeometry() != nativeBox.getSurface()) return 36;
    RayHit boxDetail(RayHit::DETAIL_NORMAL, false);
    if (!nativeBox.doIntersectionFirstHit(slabRay, &boxDetail) ||
        boxDetail.getNormal().x() != -1) return 37;
    PovrayBody boxCopy(nativeBox);
    if (boxCopy.getSurface() == nativeBox.getSurface() ||
        boxCopy.doContainmentTest(Vector3Dd(0,0,0), 0) != Geometry::INSIDE) return 38;
    Box arbitraryBox(Vector3Dd(-2,-1,-3), Vector3Dd(4,3,1));
    const Ray boxRay=Ray::fromAffine(Vector3Dd(-4,0,0),Vector3Dd(1,0,0));
    RayBoundary boxBoundary;
    RaySolidClassification arbitrarySegments;
    if (arbitraryBox.queryFirstHit(boxRay,RayCrossingQuery(0,10),nullptr,&boxBoundary) != RayFirstHitStatus::Hit ||
        boxBoundary.getGeometry() != &arbitraryBox || boxBoundary.getT() != 2 ||
        arbitraryBox.classifyRay(boxRay,RayCrossingQuery(0,10),arbitrarySegments) != RaySolidQueryStatus::Supported ||
        arbitrarySegments.getBoundaries().size() != 2 || arbitrarySegments.getBoundaries().get(1).getT() != 8) return 117;
    arbitraryBox.getBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Finite ||
        boxLocalBounds.getMinimum().x() != -2 || boxLocalBounds.getMaximum().x() != 4) return 106;
    const Vector3Dd boxMin(-2,-1,-3), boxMax(4,3,1);
    if (!Box::containsBounds(Vector3Dd(-2,0,0), boxMin, boxMax) ||
        Box::containsBounds(Vector3Dd(-2.1,0,0), boxMin, boxMax) ||
        Box::normalForBounds(Vector3Dd(4,3,1), boxMin, boxMax, 1e-8).x() != 1 ||
        Box::normalForBounds(Vector3Dd(0,-1,0), boxMin, boxMax, 1e-8).y() != -1 ||
        BoxIntersector::containment(arbitraryBox, SurfaceIntersectionState(), Vector3Dd(-2,0,0), 0) !=
            Geometry::INSIDE) return 93;
    PovrayBody invertedBox(arbitraryBox.copyGeometry(), nullptr, nullptr, nullptr,
        false, stateRegions, stateRegions);
    invertedBox.invert();
    if (invertedBox.classifyRay(boxRay,RayCrossingQuery(0,10),arbitrarySegments) != RaySolidQueryStatus::Supported ||
        arbitrarySegments.getInsideSegments().size() != 3 || !arbitrarySegments.getInsideSegments().get(0) ||
        arbitrarySegments.getInsideSegments().get(1) || !arbitrarySegments.getInsideSegments().get(2) ||
        !arbitrarySegments.getBoundaries().get(0).isNormalReversed()) return 118;
    TestCrossingCollector invertedBoxEvents;
    if (invertedBox.emitRayCrossings(boxRay,RayCrossingQuery(0,10),invertedBoxEvents) != RayCrossingSupport::Supported ||
        invertedBoxEvents.hits.size() != 2 || invertedBoxEvents.hits.get(0)->getKind() != RayCrossing::Kind::Leaving ||
        !invertedBoxEvents.hits.get(0)->isNormalReversed()) return 119;
    invertedBox.getWorldBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Unbounded) return 107;
    if (invertedBox.doContainmentTest(Vector3Dd(-2,0,0), 0) != Geometry::OUTSIDE ||
        invertedBox.doContainmentTest(Vector3Dd(-2.1,0,0), 0) != Geometry::INSIDE ||
        invertedBox.classifyPoint(Vector3Dd(0,0,0), 0) != GeometryContainment::Outside) return 94;
    const Vector3Dd origins[] = {Vector3Dd(-4,0,0), Vector3Dd(5,0,0),
        Vector3Dd(0,0,0), Vector3Dd(5,0,0)};
    const Vector3Dd directions[] = {Vector3Dd(1,0,0), Vector3Dd(-1,0,0),
        Vector3Dd(1,0,0), Vector3Dd(0,1,0)};
    const bool expectedHit[] = {true, true, true, false};
    const double expectedNear[] = {2,1,4,0};
    const double expectedFar[] = {8,7,4,0};
    for (int i = 0; i < 4; ++i) {
        RayCastingQueryAdapter context(Ray::fromAffine(origins[i], directions[i]));
        double nearT = 0, farT = 0;
        const bool hit = BoxIntersector::intersect(&context.ray,
            arbitraryBox, &nearT, &farT);
        if (hit != expectedHit[i] || (hit &&
            (nearT != expectedNear[i] || farT != expectedFar[i]))) return 39;
    }
    PovrayBody nativePlane(new InfinitePlane(1,0,0,0), nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    TestCrossingCollector planeCrossings;
    if (nativePlane.emitRayCrossings(
            slabRay, RayCrossingQuery(0,10), planeCrossings) != RayCrossingSupport::Supported ||
        planeCrossings.hits.size() != 1 || planeCrossings.hits.get(0)->getT() != 3 ||
        planeCrossings.hits.get(0)->getGeometry() != nativePlane.getSurface()) return 40;
    RayHit planeDetail(RayHit::DETAIL_NORMAL, false);
    if (!nativePlane.doIntersectionFirstHit(slabRay, &planeDetail) ||
        planeDetail.getNormal().x() != 1) return 41;
    PlanarHalfSpace sharedPlane(1,0,0,0);
    sharedPlane.getBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Unbounded) return 108;
    RayBoundary sharedPlaneBoundary;
    RayHit sharedPlaneHit(RayHit::DETAIL_NONE, false);
    TestCrossingCollector sharedPlaneEvents;
    RaySolidClassification sharedPlaneSegments;
    if (sharedPlane.queryFirstHit(slabRay, RayCrossingQuery(0,10), &sharedPlaneHit,
            &sharedPlaneBoundary) != RayFirstHitStatus::Hit ||
        sharedPlaneBoundary.getGeometry() != &sharedPlane ||
        sharedPlaneBoundary.getT() != 3 ||
        sharedPlane.emitRayCrossings(slabRay, RayCrossingQuery(0,10), sharedPlaneEvents) !=
            RayCrossingSupport::Supported || sharedPlaneEvents.hits.size() != 1 ||
        sharedPlaneEvents.hits.get(0)->getGeometry() != &sharedPlane ||
        sharedPlane.classifyPoint(Vector3Dd(-1,0,0), 0) != GeometryContainment::Inside ||
        sharedPlane.classifyRay(slabRay, RayCrossingQuery(0,10), sharedPlaneSegments) !=
            RaySolidQueryStatus::Supported || sharedPlaneSegments.getBoundaries().size() != 1 ||
        sharedPlaneSegments.getBoundaries().get(0).getGeometry() != &sharedPlane) return 109;
    RayCastingQueryAdapter planeContext(slabRay);
    double planeDepth = 0;
    SurfaceIntersectionState planeState;
    if (!PlaneIntersector::intersect(&planeContext.ray, sharedPlane, planeState, &planeDepth) ||
        planeDepth != 3) return 42;
    planeContext.ray.setPrimaryRay(true);
    if (!PlaneIntersector::intersect(&planeContext.ray, sharedPlane, planeState, &planeDepth) ||
        planeDepth != 3 || !planeState.isViewpointCached()) return 43;
    java::ArrayList<PovrayBody*> planeRegions(0);
    PovrayBody scaledPlane(new PlanarHalfSpace(2,0,0,-4), nullptr, nullptr, nullptr, false,
        planeRegions, planeRegions);
    const PlanarHalfSpace* scaledSurface = static_cast<const PlanarHalfSpace*>(scaledPlane.getSurface());
    if (scaledPlane.getSurfaceFamily() != SurfaceDetailFamily::Plane ||
        scaledPlane.getCsg() != nullptr || scaledPlane.getLight() != nullptr ||
        scaledSurface->getBoundaryPlane().getCoefficients().x() != 2 ||
        scaledSurface->classifyPoint(Vector3Dd(1,0,0), 0) != GeometryContainment::Inside ||
        !PlaneIntersector::intersect(&planeContext.ray, *scaledSurface, SurfaceIntersectionState(), &planeDepth) ||
        planeDepth != 5) return 90;
    PovrayBody independentPlane(scaledPlane);
    scaledPlane.invert();
    if (scaledSurface->getBoundaryPlane().getCoefficients().x() != -2 ||
        scaledSurface->getBoundaryPlane().getConstantCoefficient() != 4 ||
        scaledPlane.isSurfaceInverted() ||
        scaledSurface->classifyPoint(Vector3Dd(1,0,0), 0) != GeometryContainment::Outside ||
        !PlaneIntersector::intersect(&planeContext.ray, *scaledSurface, SurfaceIntersectionState(), &planeDepth) ||
        planeDepth != 5) return 91;
    if (independentPlane.getSurface() == scaledPlane.getSurface() ||
        static_cast<const PlanarHalfSpace*>(independentPlane.getSurface())->
            getBoundaryPlane().getConstantCoefficient() != -4) return 92;
    PovrayBody halfSpace(new PlanarHalfSpace(1,0,0,0), nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    TestCrossingCollector halfCrossings;
    if (halfSpace.emitRayCrossings(
            slabRay, RayCrossingQuery(0,10), halfCrossings) != RayCrossingSupport::Supported ||
        halfCrossings.hits.size() != 1 || halfCrossings.hits.get(0)->getT() != 3 ||
        halfCrossings.hits.get(0)->getGeometry() != halfSpace.getSurface() ||
        halfSpace.doContainmentTest(Vector3Dd(-1,0,0), 0) != Geometry::INSIDE ||
        halfSpace.doContainmentTest(Vector3Dd(1,0,0), 0) != Geometry::OUTSIDE) return 44;
    PovrayBody triangleMesh(new TriangleMesh(), nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    triangleMesh.setTriangleTraversal(new ProjectedTriangleTraversal(static_cast<TriangleMesh*>(triangleMesh.getGeometry())));
    triangleMesh.getTriangleTraversal()->addTriangle(
        Vector3Dd(0,0,0), Vector3Dd(2,0,0), Vector3Dd(0,2,0));
    const Ray triangleRay = Ray::fromAffine(Vector3Dd(0.5,0.5,4), Vector3Dd(0,0,-2));
    TestCrossingCollector triangleCrossings;
    if (triangleMesh.emitRayCrossings(
            triangleRay, RayCrossingQuery(0,10), triangleCrossings) != RayCrossingSupport::Supported ||
        triangleCrossings.hits.size() != 1 || triangleCrossings.hits.get(0)->getT() != 2 ||
        triangleCrossings.hits.get(0)->getGeometry() != triangleMesh.getSurface() ||
        triangleCrossings.hits.get(0)->getSurfaceIndex() != 0) return 45;
    const TriangleMesh* sharedTriangleMesh = dynamic_cast<const TriangleMesh*>(triangleMesh.getSurface());
    if (sharedTriangleMesh == nullptr || sharedTriangleMesh->getNumTriangles() != 1) return 49;
    GeometryBounds triangleBounds;
    triangleMesh.getSurfaceBounds(triangleBounds);
    if (triangleBounds.getKind() != GeometryBounds::Kind::Finite) return 129;
    sharedTriangleMesh->getBounds(triangleBounds);
    if (triangleBounds.getKind() != GeometryBounds::Kind::Finite ||
        triangleBounds.getMinimum().x() != 0 || triangleBounds.getMaximum().x() != 2 ||
        triangleBounds.getMaximum().y() != 2) return 50;
    TriangleMesh* placedTriangle = new TriangleMesh();
    PovrayBody triangleBody(placedTriangle,nullptr,nullptr,nullptr,false,noRegions,noRegions);
    triangleBody.setTriangleTraversal(new ProjectedTriangleTraversal(placedTriangle));
    triangleBody.getTriangleTraversal()->addTriangle(
        Vector3Dd(0,0,0),Vector3Dd(2,0,0),Vector3Dd(0,2,0));
    { Vector3Dd offset(0,0,5); triangleBody.translateOwnerOnly(&offset); }
    TestCrossingCollector placedTriangleEvents;
    if (triangleBody.emitRayCrossings(Ray::fromAffine(Vector3Dd(0.5,0.5,9),Vector3Dd(0,0,-2)),
            RayCrossingQuery(0,10),placedTriangleEvents) != RayCrossingSupport::Supported ||
        placedTriangleEvents.hits.size()!=1 || placedTriangleEvents.hits.get(0)->getT()!=2 ||
        placedTriangleEvents.hits.get(0)->getGeometry()!=placedTriangle ||
        placedTriangleEvents.hits.get(0)->getSurfaceIndex()!=0 || placedTriangleEvents.hits.get(0)->getInstanceCount()!=1 ||
        placedTriangleEvents.hits.get(0)->getBody()!=&triangleBody) return 134;
    PovrayBody normalTriangleCopy(triangleMesh);
    if (normalTriangleCopy.getSurface() == triangleMesh.getSurface()) return 51;
    TriangleMesh* nativeMesh = new TriangleMesh();
    nativeMesh->initVertexPositionsArray(3);
    java::ArrayList<double>& nativePositions = nativeMesh->getVertexPositions();
    const double nativeVertices[] = {0,0,0, 2,0,0, 0,2,0};
    for (int i = 0; i < 9; ++i) nativePositions.get(i) = nativeVertices[i];
    nativeMesh->initTriangleArrays(1);
    nativeMesh->setTriangleAt(0, Triangle(0,1,2));
    PovrayBody genericTriangle(nativeMesh, nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    TestCrossingCollector genericTriangleCrossings;
    if (genericTriangle.emitRayCrossings(
            triangleRay, RayCrossingQuery(0,10), genericTriangleCrossings) != RayCrossingSupport::Supported ||
        genericTriangleCrossings.hits.size() != 1 || genericTriangleCrossings.hits.get(0)->getSurfaceIndex() != 0 ||
        genericTriangleCrossings.hits.get(0)->getGeometry() != nativeMesh) return 53;
    RayHit genericTriangleDetail(RayHit::DETAIL_NORMAL, false);
    if (!genericTriangle.doIntersectionFirstHit(triangleRay, &genericTriangleDetail) ||
        genericTriangleDetail.getNormal().z() != 1) return 54;
    java::ArrayList<double>& nativeNormals = nativeMesh->getTriangleNormals();
    nativeNormals.get(0) = 0.25; nativeNormals.get(1) = 0.5; nativeNormals.get(2) = 0.75;
    const int originalFirst = nativeMesh->getTriangleIndexes().get(0);
    const int originalSecond = nativeMesh->getTriangleIndexes().get(1);
    genericTriangle.setTriangleTraversal(new ProjectedTriangleTraversal(static_cast<TriangleMesh*>(genericTriangle.getGeometry())));
    if (nativeMesh->getTriangleIndexes().get(0) != originalFirst ||
        nativeMesh->getTriangleIndexes().get(1) != originalSecond ||
        nativeNormals.get(0) != 0.25 || nativeNormals.get(1) != 0.5 || nativeNormals.get(2) != 0.75) return 57;
    TestCrossingCollector projectedNativeCrossings;
    if (genericTriangle.emitRayCrossings(
            triangleRay, RayCrossingQuery(0,10), projectedNativeCrossings) != RayCrossingSupport::Supported ||
        projectedNativeCrossings.hits.size() != 1 || projectedNativeCrossings.hits.get(0)->getT() != 2 ||
        projectedNativeCrossings.hits.get(0)->getGeometry() != nativeMesh ||
        projectedNativeCrossings.hits.get(0)->getSurfaceIndex() != 0) return 58;
    TriangleMesh* badMesh = new TriangleMesh();
    badMesh->initVertexPositionsArray(3);
    badMesh->initTriangleArrays(1);
    badMesh->setTriangleAt(0, Triangle(0,1,99));
    PovrayBody invalidTriangle(badMesh, nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    bool rejectedInvalidMesh = false;
    try { invalidTriangle.setTriangleTraversal(new ProjectedTriangleTraversal(static_cast<TriangleMesh*>(invalidTriangle.getGeometry()))); }
    catch (const java::IllegalArgumentException&) { rejectedInvalidMesh = true; }
    if (!rejectedInvalidMesh) return 59;
    RayCastingQueryAdapter triangleContext(triangleRay);
    triangleContext.ray.setPrimaryRay(true);
    for (int i = 0; i < 2; ++i) {
        java::PriorityQueue<IntersectionCandidate>* queue = triangleContext.pool.pop();
        const int hit = triangleMesh.doIntersectionForAllRayCrossings(&triangleContext.ray, queue);
        const bool correct = hit && queue->size() == 1 && queue->peek().getIntersection().getT() == 2;
        triangleContext.pool.push(queue);
        if (!correct) return 46;
    }
    PovrayBody cachedTriangleCopy(triangleMesh);
    RayCastingQueryAdapter shiftedTriangleContext(
        Ray::fromAffine(Vector3Dd(0.5,0.5,6), Vector3Dd(0,0,-2)));
    shiftedTriangleContext.ray.setPrimaryRay(true);
    java::PriorityQueue<IntersectionCandidate>* shiftedQueue = shiftedTriangleContext.pool.pop();
    const int shiftedHit = cachedTriangleCopy.doIntersectionForAllRayCrossings(
        &shiftedTriangleContext.ray, shiftedQueue);
    const bool shiftedCorrect = shiftedHit && shiftedQueue->size() == 1 &&
        shiftedQueue->peek().getIntersection().getT() == 3;
    shiftedTriangleContext.pool.push(shiftedQueue);
    if (!shiftedCorrect) return 55;
    java::ArrayList<PovrayBody*> triangleUnionRegions(0);
    PovrayBody triangleUnionBody(nullptr, nullptr, nullptr, nullptr, false, triangleUnionRegions, triangleUnionRegions);
    triangleUnionBody.setCsg(new ConstructiveSolidGeometry(CsgOperation::UNION));
    ConstructiveSolidGeometry& triangleUnion = *triangleUnionBody.getCsg();
    TriangleMesh* csgMesh = static_cast<TriangleMesh*>(normalTriangleCopy.getGeometry()->copyGeometry());
    CsgOperand* csgTriangle = new CsgOperand(csgMesh, nullptr);
    csgTriangle->setTriangleTraversal(
        new ProjectedTriangleTraversal(*normalTriangleCopy.getTriangleTraversal(), csgMesh));
    triangleUnion.addOperand(csgTriangle);
    const Geometry* csgLeaf = triangleUnion.getOperands().get(0)->getSurface();
    TestCrossingCollector csgTriangleCrossings;
    if (triangleUnionBody.emitRayCrossings(
            triangleRay, RayCrossingQuery(0,10), csgTriangleCrossings) != RayCrossingSupport::Supported ||
        csgTriangleCrossings.hits.size() != 1 || csgTriangleCrossings.hits.get(0)->getGeometry() != csgLeaf ||
        csgTriangleCrossings.hits.get(0)->getSurfaceIndex() != 0) return 56;
    triangleMesh.invert();
    triangleMesh.getSurfaceBounds(triangleBounds);
    const bool triangleIsUnbounded=triangleMesh.getAABB().isUnbounded();
    if (triangleBounds.getKind() != GeometryBounds::Kind::Unbounded || !triangleIsUnbounded) return 130;
    TestCrossingCollector invertedInterior;
    if (triangleMesh.emitRayCrossings(
            triangleRay, RayCrossingQuery(0,10), invertedInterior) != RayCrossingSupport::Supported ||
        invertedInterior.hits.size() != 0) return 47;
    TestCrossingCollector invertedExterior;
    if (triangleMesh.emitRayCrossings(
            Ray::fromAffine(Vector3Dd(3,3,4), Vector3Dd(0,0,-2)),
            RayCrossingQuery(0,10), invertedExterior) != RayCrossingSupport::Supported ||
        invertedExterior.hits.size() != 1 || invertedExterior.hits.get(0)->getT() != 2) return 48;
    PovrayBody combinedTriangles(new TriangleMesh(), nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    combinedTriangles.setTriangleTraversal(new ProjectedTriangleTraversal(static_cast<TriangleMesh*>(combinedTriangles.getGeometry())));
    combinedTriangles.getTriangleTraversal()->appendFrom(
        *normalTriangleCopy.getTriangleTraversal(), 0);
    combinedTriangles.getTriangleTraversal()->appendFrom(
        *triangleMesh.getTriangleTraversal(), 0);
    TestCrossingCollector mergedInterior, mergedExterior;
    if (combinedTriangles.emitRayCrossings(
            triangleRay, RayCrossingQuery(0,10), mergedInterior) != RayCrossingSupport::Supported ||
        mergedInterior.hits.size() != 1 ||
        combinedTriangles.emitRayCrossings(
            Ray::fromAffine(Vector3Dd(3,3,4), Vector3Dd(0,0,-2)),
            RayCrossingQuery(0,10), mergedExterior) != RayCrossingSupport::Supported ||
        mergedExterior.hits.size() != 1 || mergedInterior.hits.get(0)->getSurfaceIndex() != 0 ||
        mergedExterior.hits.get(0)->getSurfaceIndex() != 1) return 52;
    PovrayBody unsupported(new Torus(2,1), nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    bool rejectedUnsupported = false;
    try { unsupported.doIntersectionFirstHitViaCrossings(&slabContext.ray, slabHit); }
    catch (const java::UnsupportedOperationException&) { rejectedUnsupported = true; }
    if (!rejectedUnsupported) return 34;
    PovrayBody reversedBoundary(new TestSlabGeometry(true), nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    TestCrossingCollector preservedProvenance;
    if (reversedBoundary.emitRayCrossings(
            slabRay, RayCrossingQuery(0,10), preservedProvenance) != RayCrossingSupport::Supported ||
        preservedProvenance.hits.size() != 2 || !preservedProvenance.hits.get(0)->isNormalReversed()) return 35;
    Sphere* intrinsicPointer = new Sphere(2.0);
    PovrayBody bridge(intrinsicPointer, nullptr, nullptr, nullptr, false, bindingRegions, bindingRegions);
    const Sphere& intrinsic = *intrinsicPointer;
    intrinsicPointer->setRadius(3.0);
    if (intrinsic.getRadius() != 3.0 || intrinsic.implicitValue(Vector3Dd(3,0,0)) != 0) return 21;
    intrinsicPointer->setRadius(2.0);
    if (bridge.doContainmentTest(Vector3Dd(2,0,0), 0.0) != Geometry::OUTSIDE ||
        bridge.doContainmentTest(Vector3Dd(2,0,0), 0.01) != Geometry::INSIDE) return 24;
    PovrayBody bridgeBody(new Sphere(2.0), nullptr, nullptr, nullptr,
        false, stateRegions, stateRegions);
    bridgeBody.invert();
    if (bridgeBody.doContainmentTest(Vector3Dd(3,0,0), 0.0) != Geometry::INSIDE) return 25;
    RayHit nativeHit(RayHit::DETAIL_NONE, false);
    const Ray nativeRay = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(1,0,0));
    if (intrinsic.queryFirstHit(nativeRay, RayCrossingQuery(0,10), &nativeHit) != RayFirstHitStatus::Hit ||
        nativeHit.getHitDistance() != 1.0) return 22;
    TestCrossingCollector nativeCrossings;
    if (intrinsic.emitRayCrossings(nativeRay, RayCrossingQuery(0,10), nativeCrossings) !=
            RayCrossingSupport::Supported || nativeCrossings.hits.size() != 2 ||
        nativeCrossings.hits.get(0)->getT() != 1.0 || nativeCrossings.hits.get(1)->getT() != 5.0) return 26;
    PovrayBody bridgeCopy(bridge);
    intrinsicPointer->setRadius(1.0);
    const Sphere* copiedSphere = dynamic_cast<const Sphere*>(bridgeCopy.getSurface());
    if (copiedSphere == nullptr || copiedSphere->getRadius() != 2.0 || intrinsic.getRadius() != 1.0) return 23;
    TestCrossingCollector bridgeCrossings;
    if (bridgeCopy.emitRayCrossings(nativeRay, RayCrossingQuery(0,10), bridgeCrossings) !=
            RayCrossingSupport::Supported || bridgeCrossings.hits.size() != 2 ||
        bridgeCrossings.hits.get(0)->getGeometry() != copiedSphere ||
        bridgeCrossings.hits.get(1)->getGeometry() != copiedSphere) return 27;
    java::ArrayList<PovrayBody*> shellRegions(0);
    PovrayBody shellBody(nullptr, nullptr, nullptr, nullptr, false, shellRegions, shellRegions);
    shellBody.setCsg(new ConstructiveSolidGeometry(CsgOperation::DIFFERENCE, CsgBodyEvaluator::ROTH));
    ConstructiveSolidGeometry& shell = *shellBody.getCsg();
    Sphere* outer = new Sphere(2.0);
    Sphere* inner = new Sphere(1.0);
    shell.addShape(outer, nullptr);
    shell.addShape(inner, nullptr);
    const CsgExpression* commonExpression = &shell;
    if (commonExpression->getOperation() != CsgOperation::DIFFERENCE ||
        commonExpression->getOperandCount() != 2 ||
        commonExpression->getOperand(0)->getGeometry() != outer ||
        commonExpression->getOperand(1)->getGeometry() != inner ||
        commonExpression->getOperand(0)->getChildExpression() != nullptr ||
        commonExpression->getOperand(-1) != nullptr || commonExpression->getOperand(2) != nullptr) return 120;
    ConstructiveSolidGeometry commonParent(CsgOperation::UNION, CsgBodyEvaluator::ROTH);
    ConstructiveSolidGeometry* commonChild = new ConstructiveSolidGeometry(CsgOperation::INTERSECTION, CsgBodyEvaluator::ROTH);
    commonChild->addShape(new Sphere(1), nullptr);
    commonParent.addNested(commonChild, nullptr,
        new Matrix4x4d(Matrix4x4d().translation(5,0,0).transpose()),
        new Matrix4x4d(Matrix4x4d().translation(-5,0,0).transpose()));
    const CsgExpression* commonParentView = &commonParent;
    Matrix4x4d operandForward, operandInverse;
    if (commonParentView->getOperand(0)->queryAffinePlacement(operandForward,operandInverse) != AffinePlacementStatus::Valid ||
        operandInverse.multiply(Vector3Dd()).x() != -5 ||
        commonParentView->getOperand(0)->getChildExpression() != static_cast<CsgExpression*>(commonChild) ||
        commonParentView->getOperand(0)->getAffinePlacement().multiply(Vector3Dd()).x() != 5 ||
        commonParentView->getOperand(0)->getChildExpression()->getOperation() != CsgOperation::INTERSECTION) return 121;
    shell.getBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Finite ||
        boxLocalBounds.getMinimum().x() != -2 || boxLocalBounds.getMaximum().x() != 2) return 110;
    ConstructiveSolidGeometry placedCsg(CsgOperation::UNION, CsgBodyEvaluator::ROTH);
    placedCsg.addShape(new Sphere(1), nullptr,
        new Matrix4x4d(Matrix4x4d().translation(5,0,0).transpose()),
        new Matrix4x4d(Matrix4x4d().translation(-5,0,0).transpose()));
    placedCsg.getBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Finite ||
        boxLocalBounds.getMinimum().x() != 4 || boxLocalBounds.getMaximum().x() != 6) return 111;
    placedCsg.invert();
    placedCsg.getBounds(boxLocalBounds);
    if (boxLocalBounds.getKind() != GeometryBounds::Kind::Unbounded) return 112;
    const SceneSolid* sharedGeometry = &shellBody;
    TestCrossingCollector crossings;
    if (sharedGeometry->emitRayCrossings(Ray(Vector3Dd(-3,0,0),Vector3Dd(1,0,0)),
        RayCrossingQuery(0.001,10), crossings) != RayCrossingSupport::Supported) return 4;
    const double expected[] = {1,2,4,5};
    if (crossings.hits.size() != 4) return 5;
    for (int i=0;i<4;++i) {
        if (std::abs(crossings.hits.get(i)->getT()-expected[i]) > 1e-10 || !crossings.hits.get(i)->getGeometry()) return 6;
    }
    if (crossings.hits.get(0)->getGeometry() != outer ||
        crossings.hits.get(1)->getGeometry() != inner ||
        crossings.hits.get(2)->getGeometry() != inner ||
        crossings.hits.get(3)->getGeometry() != outer) return 28;
    IntersectionAttributes attributes;
    java::ArrayList<PovrayBody*> ownerRegions;
    PovrayBody owner(new Sphere(1.0), nullptr, nullptr, nullptr,
        false, ownerRegions, ownerRegions);
    for (int i=0;i<8;++i) attributes.pushDetailOwner(&owner);
    bool rejectedOverflow = false;
    try { attributes.pushDetailOwner(&owner); }
    catch (const std::overflow_error&) { rejectedOverflow = true; }
    if (!rejectedOverflow || attributes.getDetailOwnerCount()!=8) return 7;

    const int width = 41, height = 29;
    SimpleScene scene;
    auto* camera = new Camera();
    camera->setPosition(Vector3Dd(-5,-5,5));
    camera->setRotation(Matrix4x4d().eulerAnglesRotation(M_PI/4, -35*M_PI/180, 0));
    camera->updateViewportResize(width,height);
    auto* background = new SimpleBackground();
    background->setColor(0.2,0.3,0.4);
    java::ArrayList<PovrayBody*> regions;
    auto* material = new SimpleMaterial(SimpleMaterial().withDiffuse(ColorRgb(0.8,0.5,0.3)));
    auto* bodySphere = new Sphere(1.0);
    auto* body = new PovrayBody(bodySphere, material, nullptr,
        nullptr, false, regions, regions);
    const SceneSolid* sharedBody = body;
    if (sharedBody->getSurfaceMaterial()!=material) return 8;
    TestCrossingCollector bodyCrossings;
    if (sharedBody->emitRayCrossings(Ray(Vector3Dd(-3,0,0),Vector3Dd(1,0,0)),
        RayCrossingQuery(0.001,10), bodyCrossings) != RayCrossingSupport::Supported) return 9;
    if (bodyCrossings.hits.size()!=2 || bodyCrossings.hits.get(0)->getBody()!=body ||
        bodyCrossings.hits.get(0)->getMaterial()!=material ||
        bodyCrossings.hits.get(0)->getGeometry()!=bodySphere ||
        bodyCrossings.hits.get(1)->getGeometry()!=bodySphere) return 10;
    // VITRAL renders the sphere through its own scene body: the POV body is
    // not a SimpleBody and VITRAL renderers draw SimpleBody appearance.
    auto* vitralBody = new SimpleBody();
    vitralBody->setGeometry(new Sphere(1.0));
    vitralBody->setMaterialReference(material);
    scene.addBody(vitralBody);
    scene.addCamera(camera);
    scene.addBackground(background);
    scene.addLight(new PointLight(Vector3Dd(3,-3,4), ColorRgb(1,1,1)));
    auto* snapshot = scene.exportToSimpleSceneSnapshot(width,height);
    RGBImageUncompressed serial, parallel;
    if (!serial.init(width,height) || !parallel.init(width,height)) return 1;
    RendererConfiguration quality;
    SimpleRaytracer renderer;
    renderer.execute(&serial, &quality, snapshot, nullptr);
    ParallelRaytracer concurrent;
    concurrent.execute(&parallel, &quality, snapshot, false);
    concurrent.dispose();
    int differentFromCorner = 0;
    RGBPixel corner;
    serial.getPixelRgb(0,0,&corner);
    for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
        RGBPixel a,b;
        serial.getPixelRgb(x,y,&a);
        parallel.getPixelRgb(x,y,&b);
        if (a.getR()!=b.getR() || a.getG()!=b.getG() || a.getB()!=b.getB()) return 2;
        if (a.getR()!=corner.getR() || a.getG()!=corner.getG() || a.getB()!=corner.getB()) ++differentFromCorner;
    }
    delete snapshot;
    scene.clearOwnedElements();
    delete body;
    if (!differentFromCorner) { std::fprintf(stderr,"Shared sphere was not rendered\n"); return 3; }
    // Stage G-7: the POV render evaluators against the shared evaluators on
    // the same expressions. Agreement is required where the policies are the
    // same; documented policy differences are asserted explicitly.
    {
        // The certified membership test classifies a leaf through its view
        // (PovrayBody::classifyPointCertified), which applies invert and
        // clipped_by. The SIGN test, VITRAL's default, asks the bare geometry
        // and so misses an inverted subtrahend (the Morgan shell below).
        struct MembershipTestScope {
            CsgMembershipTest previous;
            explicit MembershipTestScope(CsgMembershipTest test) :
                previous(CsgCrossingMembershipFilter::getMembershipTest())
            { CsgCrossingMembershipFilter::setMembershipTest(test); }
            ~MembershipTestScope() { CsgCrossingMembershipFilter::setMembershipTest(previous); }
        } certifiedMembership(CsgMembershipTest::CERTIFIED_BALL);
        const Ray xRay=Ray::fromAffine(Vector3Dd(-5,0,0),Vector3Dd(1,0,0));
        const RayCrossingQuery window(0.001,20);
        Matrix4x4d* shiftA=new Matrix4x4d(Matrix4x4d().translation(1.5,0,0).transpose());
        Matrix4x4d* shiftAInverse=new Matrix4x4d(Matrix4x4d().translation(-1.5,0,0).transpose());
        Matrix4x4d* shiftB=new Matrix4x4d(Matrix4x4d().translation(1.5,0,0).transpose());
        Matrix4x4d* shiftBInverse=new Matrix4x4d(Matrix4x4d().translation(-1.5,0,0).transpose());
        java::ArrayList<PovrayBody*> rothUnionRegions(0);
        PovrayBody rothUnionBody(nullptr, nullptr, nullptr, nullptr, false, rothUnionRegions, rothUnionRegions);
        rothUnionBody.setCsg(new ConstructiveSolidGeometry(CsgOperation::UNION, CsgBodyEvaluator::ROTH));
        ConstructiveSolidGeometry& rothUnion = *rothUnionBody.getCsg();
        rothUnion.addShape(new Sphere(1),nullptr);
        rothUnion.addShape(new Sphere(1),nullptr,shiftA,shiftAInverse);
        java::ArrayList<PovrayBody*> morganUnionRegions(0);
        PovrayBody morganUnionBody(nullptr, nullptr, nullptr, nullptr, false, morganUnionRegions, morganUnionRegions);
        morganUnionBody.setCsg(new ConstructiveSolidGeometry(CsgOperation::UNION));
        ConstructiveSolidGeometry& morganUnion = *morganUnionBody.getCsg();
        morganUnion.addShape(new Sphere(1),nullptr);
        morganUnion.addShape(new Sphere(1),nullptr,shiftB,shiftBInverse);
        TestCrossingCollector rothRender, morganRender;
        if (rothUnionBody.emitRayCrossings(xRay,window,rothRender)!=RayCrossingSupport::Supported ||
            morganUnionBody.emitRayCrossings(xRay,window,morganRender)!=RayCrossingSupport::Supported) return 200;
        CsgRayClassification sharedRoth;
        CsgRaySurfaceEvents sharedHeuristic;
        if (CsgRothRayClassifier::classify(rothUnion,xRay,window,sharedRoth)!=RaySolidQueryStatus::Supported ||
            CsgCrossingMembershipFilter::select(morganUnion,xRay,window,1e-6,sharedHeuristic)!=RaySolidQueryStatus::Supported) return 201;
        // Roth: one entry and one exit; the heuristic keeps internal surfaces.
        if (rothRender.hits.size()!=2 || sharedRoth.getSolid().getBoundaries().size()!=2) return 202;
        for (long int i=0;i<2;++i)
            if (std::abs(rothRender.hits.get(i)->getT()-sharedRoth.getSolid().getBoundaries().get(i).getT())>1e-12) return 203;
        if (morganRender.hits.size()!=4 || sharedHeuristic.size()!=4) return 204;
        for (long int i=0;i<4;++i)
            if (std::abs(morganRender.hits.get(i)->getT()-sharedHeuristic.getT(i))>1e-12) return 205;
        if (!sharedRoth.getVersions().isCurrent()) return 206;
        rothUnion.getOperands().get(1)->translate(new Vector3Dd(0.1,0,0));
        if (sharedRoth.getVersions().isCurrent()) return 207;

        // Morgan difference as the parser builds it: an intersection with an
        // inverted subtrahend. Both shared evaluators agree with the render.
        java::ArrayList<PovrayBody*> shellRegions(0);
        PovrayBody shellBody(nullptr, nullptr, nullptr, nullptr, false, shellRegions, shellRegions);
        shellBody.setCsg(new ConstructiveSolidGeometry(CsgOperation::INTERSECTION));
        ConstructiveSolidGeometry& shell = *shellBody.getCsg();
        shell.addShape(new Sphere(2),nullptr);
        shell.addShape(new Sphere(1),nullptr);
        shell.getOperands().get(1)->invert();
        TestCrossingCollector shellRender;
        CsgRayClassification shellRoth;
        CsgRaySurfaceEvents shellHeuristic;
        if (shellBody.emitRayCrossings(xRay,window,shellRender)!=RayCrossingSupport::Supported ||
            CsgRothRayClassifier::classify(shell,xRay,window,shellRoth)!=RaySolidQueryStatus::Supported ||
            CsgCrossingMembershipFilter::select(shell,xRay,window,1e-6,shellHeuristic)!=RaySolidQueryStatus::Supported) return 208;
        const double shellT[4]={3,4,6,7};
        if (shellRender.hits.size()!=4 || shellRoth.getSolid().getBoundaries().size()!=4 || shellHeuristic.size()!=4) return 209;
        for (int i=0;i<4;++i) {
            if (std::abs(shellRender.hits.get(i)->getT()-shellT[i])>1e-12 ||
                std::abs(shellRoth.getSolid().getBoundaries().get(i).getT()-shellT[i])>1e-12 ||
                std::abs(shellHeuristic.getT(i)-shellT[i])>1e-12) return 210;
        }

        // Touching boxes: the POV Roth merge processes the left exit before
        // the right entry and reports a zero-length gap; the shared grouped
        // policy gives the regularized single segment.
        java::ArrayList<PovrayBody*> touchingRegions(0);
        PovrayBody touchingBody(nullptr, nullptr, nullptr, nullptr, false, touchingRegions, touchingRegions);
        touchingBody.setCsg(new ConstructiveSolidGeometry(CsgOperation::UNION, CsgBodyEvaluator::ROTH));
        ConstructiveSolidGeometry& touching = *touchingBody.getCsg();
        touching.addShape(new Box(Vector3Dd(-1,-1,-1),Vector3Dd(1,1,1)),nullptr);
        touching.addShape(new Box(Vector3Dd(1,-1,-1),Vector3Dd(3,1,1)),nullptr);
        TestCrossingCollector touchingRender;
        CsgRayClassification touchingRoth;
        if (touchingBody.emitRayCrossings(xRay,window,touchingRender)!=RayCrossingSupport::Supported ||
            CsgRothRayClassifier::classify(touching,xRay,window,touchingRoth)!=RaySolidQueryStatus::Supported) return 211;
        if (touchingRender.hits.size()!=4 || touchingRender.hits.get(1)->getT()!=6 || touchingRender.hits.get(2)->getT()!=6) return 212;
        if (touchingRoth.getSolid().getBoundaries().size()!=2 || touchingRoth.getSolid().getBoundaries().get(0).getT()!=4 ||
            touchingRoth.getSolid().getBoundaries().get(1).getT()!=8) return 213;

        // Coincident spheres: the boundary-inclusive heuristic keeps both
        // faces, as the Morgan render does; Roth reports one face each.
        java::ArrayList<PovrayBody*> sameRegions(0);
        PovrayBody sameBody(nullptr, nullptr, nullptr, nullptr, false, sameRegions, sameRegions);
        sameBody.setCsg(new ConstructiveSolidGeometry(CsgOperation::INTERSECTION));
        ConstructiveSolidGeometry& same = *sameBody.getCsg();
        same.addShape(new Sphere(1),nullptr);
        same.addShape(new Sphere(1),nullptr);
        TestCrossingCollector sameRender;
        CsgRaySurfaceEvents sameHeuristic;
        CsgRayClassification sameRoth;
        if (sameBody.emitRayCrossings(xRay,window,sameRender)!=RayCrossingSupport::Supported ||
            CsgCrossingMembershipFilter::select(same,xRay,window,1e-6,sameHeuristic)!=RaySolidQueryStatus::Supported ||
            CsgRothRayClassifier::classify(same,xRay,window,sameRoth)!=RaySolidQueryStatus::Supported) return 214;
        if (sameRender.hits.size()!=4 || sameHeuristic.size()!=4 || sameRoth.getSolid().getBoundaries().size()!=2) return 215;
        if (sameRoth.getOwnerCount(0)!=2) return 216;
    }
    return 0;
}
