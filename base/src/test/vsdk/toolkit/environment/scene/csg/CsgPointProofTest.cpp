#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointAttribution.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointProof.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointWitness.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"
#include "vsdk/toolkit/environment/scene/csg/UncertifiedTestBody.h"

TEST(CsgPointProofTest, RecordsConjunctiveLeafFactsAndBoundaryOrientation) {
    // 1. Arrange
    SimpleBody outer, inner, distant;
    outer.setGeometry(new Sphere(2)); inner.setGeometry(new Sphere(1));
    distant.setGeometry(new Sphere(1));
    distant.setPosition(Vector3Dd(10,0,0));
    CsgBodyOperand a(outer), b(inner), c(distant);
    CsgTree united(CsgOperation::UNION), intersection(CsgOperation::INTERSECTION), difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(united.addOperand(a)); ASSERT_TRUE(united.addOperand(c));
    ASSERT_TRUE(intersection.addOperand(a)); ASSERT_TRUE(intersection.addOperand(b));
    ASSERT_TRUE(difference.addOperand(a)); ASSERT_TRUE(difference.addOperand(b));
    CsgPointProof proof;

    // Action
    const GeometryContainment containment1 =
        CsgPointClassification::classifyWithProof(united,Vector3Dd(5,0,0),0.1,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,containment1);
    ASSERT_TRUE(proof.isAvailable()); ASSERT_EQ(2,proof.getCount());
    EXPECT_EQ(GeometryContainment::Outside,proof.getEvidence(0)->getClassification());
    EXPECT_EQ(GeometryContainment::Outside,proof.getEvidence(1)->getClassification());
    EXPECT_EQ(&a,proof.getEvidence(0)->getPath().getOperand(0));
    EXPECT_EQ(&c,proof.getEvidence(1)->getPath().getOperand(0));
    EXPECT_DOUBLE_EQ(5,proof.getEvidence(0)->getPoint().x());
    EXPECT_DOUBLE_EQ(0.1,proof.getEvidence(0)->getTolerance());

    // Action
    const GeometryContainment containment2 =
        CsgPointClassification::classifyWithProof(intersection,Vector3Dd(),0.1,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside,containment2);
    ASSERT_EQ(2,proof.getCount());
    EXPECT_EQ(GeometryContainment::Inside,proof.getEvidence(0)->getClassification());
    EXPECT_EQ(GeometryContainment::Inside,proof.getEvidence(1)->getClassification());

    // Action
    const GeometryContainment containment3 =
        CsgPointClassification::classifyWithProof(difference,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,containment3);
    ASSERT_EQ(2,proof.getCount());
    EXPECT_EQ(GeometryContainment::Boundary,proof.getEvidence(1)->getClassification());
    EXPECT_TRUE(proof.getEvidence(1)->getPath().isReversed());
    EXPECT_EQ(nullptr,proof.getEvidence(2));

    // Action
    const GeometryContainment containment4 =
        CsgPointClassification::classifyWithProof(difference,Vector3Dd(),-1,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::InvalidInput,containment4);
    EXPECT_FALSE(proof.isAvailable());
}

TEST(CsgPointProofTest, SimplifiesEqualSpheresButNotMerelyNearbySurfaces) {
    // 1. Arrange
    SimpleBody solid, equalButDistinct, almostEqual;
    solid.setGeometry(new Sphere(1)); equalButDistinct.setGeometry(new Sphere(1));
    almostEqual.setGeometry(new Sphere(1)); almostEqual.setPosition(Vector3Dd(0.0001,0,0));
    CsgBodyOperand a(solid), alias(solid), other(equalButDistinct), nearOther(almostEqual);
    CsgTree united(CsgOperation::UNION), intersection(CsgOperation::INTERSECTION), difference(CsgOperation::DIFFERENCE), unknown(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(united.addOperand(a)); ASSERT_TRUE(united.addOperand(alias));
    ASSERT_TRUE(intersection.addOperand(a)); ASSERT_TRUE(intersection.addOperand(alias));
    ASSERT_TRUE(difference.addOperand(a)); ASSERT_TRUE(difference.addOperand(alias));
    ASSERT_TRUE(unknown.addOperand(a)); ASSERT_TRUE(unknown.addOperand(nearOther));
    CsgPointProof proof;
    CsgTree equalGeometry(CsgOperation::DIFFERENCE);
    CsgTestOperand uncertain(GeometryContainment::Indeterminate);
    CsgTree selfWithUnknown(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(equalGeometry.addOperand(a)); ASSERT_TRUE(equalGeometry.addOperand(other));
    ASSERT_TRUE(selfWithUnknown.addOperand(a)); ASSERT_TRUE(selfWithUnknown.addOperand(alias));
    ASSERT_TRUE(selfWithUnknown.addOperand(uncertain));

    // Action
    const GeometryContainment containment1 =
        CsgPointClassification::classifyWithProof(united,Vector3Dd(1,0,0),0.01,proof);
    const GeometryContainment containment2 =
        CsgPointClassification::classify(intersection,Vector3Dd(1,0,0),0.01);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,containment1);
    ASSERT_EQ(2,proof.getCount());
    EXPECT_EQ(GeometryContainment::Boundary,containment2);

    // Action
    const GeometryContainment containment3 =
        CsgPointClassification::classifyWithProof(difference,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,containment3);
    ASSERT_EQ(2,proof.getCount()); EXPECT_TRUE(proof.getEvidence(1)->getPath().isReversed());

    // Action
    const GeometryContainment containment4 =
        CsgPointClassification::classifyWithProof(equalGeometry,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,containment4);
    ASSERT_EQ(2,proof.getCount());

    // Action
    const GeometryContainment containment5 =
        CsgPointClassification::classifyWithProof(unknown,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Indeterminate,containment5);
    EXPECT_FALSE(proof.isAvailable());

    // Action
    const GeometryContainment containment6 =
        CsgPointClassification::classifyWithProof(selfWithUnknown,Vector3Dd(1,0,0),0.01,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,containment6);
    ASSERT_EQ(2,proof.getCount());
}

TEST(CsgPointProofTest, CarriesAllLeafFactsThroughPlacedNestedExpression) {
    // 1. Arrange
    SimpleBody left, right;
    left.setGeometry(new Sphere(1)); right.setGeometry(new Sphere(1));
    right.setPosition(Vector3Dd(10,0,0));
    CsgBodyOperand a(left), b(right);
    CsgTree child(CsgOperation::UNION);
    ASSERT_TRUE(child.addOperand(a)); ASSERT_TRUE(child.addOperand(b));
    CsgPlacedExpression placed(child);
    const Matrix4x4d forward=Matrix4x4d().translation(3,0,0).multiply(Matrix4x4d().scale(2,1,1));
    const Matrix4x4d inverse=Matrix4x4d().scale(0.5,1,1).multiply(Matrix4x4d().translation(-3,0,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(forward,inverse));
    CsgTree root(CsgOperation::UNION); ASSERT_TRUE(root.addOperand(placed));
    CsgPointProof proof;

    // Action
    const GeometryContainment containment =
        CsgPointClassification::classifyWithProof(root,Vector3Dd(13,0,0),0.1,proof);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside,containment);
    ASSERT_EQ(2,proof.getCount());
    EXPECT_EQ(&placed,proof.getEvidence(0)->getPath().getOperand(0));
    EXPECT_EQ(&a,proof.getEvidence(0)->getPath().getOperand(1));
    EXPECT_EQ(&placed,proof.getEvidence(1)->getPath().getOperand(0));
    EXPECT_EQ(&b,proof.getEvidence(1)->getPath().getOperand(1));
    EXPECT_NEAR(5,proof.getEvidence(0)->getPoint().x(),1e-12);
    EXPECT_GT(proof.getEvidence(0)->getTolerance(),0.05);
}

TEST(CsgPointProofTest, EquivalentUnsupportedLeafUsesCertifiedSiblingInEitherOrder) {
    // 1. Arrange
    SimpleBody sphere; UncertifiedTestBody quadric;
    sphere.setGeometry(new Sphere(1));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1));
    CsgBodyOperand a(sphere),b(quadric);
    CsgTree first(CsgOperation::UNION), second(CsgOperation::UNION), difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(first.addOperand(a));
    ASSERT_TRUE(first.addOperand(b));
    ASSERT_TRUE(second.addOperand(b));
    ASSERT_TRUE(second.addOperand(a));
    ASSERT_TRUE(difference.addOperand(b));
    ASSERT_TRUE(difference.addOperand(a));
    CsgPointAttribution owners;
    CsgPointProof proof;
    bool found=false;

    // Action
    const bool isSameSolid = a.isSameSolid(b);
    const GeometryContainment containment1 = b.classifyPointCertified(Vector3Dd(1,0,0),0.01);
    const GeometryContainment containment2 =
        CsgPointClassification::classifyWithAttribution(first,Vector3Dd(1,0,0),0.01,owners);
    const GeometryContainment containment3 =
        CsgPointClassification::classifyWithProof(second,Vector3Dd(1,0,0),0.01,proof);
    const GeometryContainment containment4 =
        CsgPointClassification::classify(difference,Vector3Dd(1,0,0),0.01);

    // Assert
    ASSERT_TRUE(isSameSolid);
    ASSERT_EQ(GeometryContainment::Unsupported,containment1);
    EXPECT_EQ(GeometryContainment::Boundary,containment2);
    ASSERT_EQ(2,owners.getCount()); EXPECT_EQ(&a,owners.getOwner(0)->getOperand(0));
    EXPECT_EQ(&b,owners.getOwner(1)->getOperand(0));

    // Action
    const GeometryContainment containment5 =
        CsgPointClassification::classifyWithAttribution(second,Vector3Dd(1,0,0),0.01,owners);

    // Assert
    EXPECT_EQ(GeometryContainment::Boundary,containment5);
    ASSERT_EQ(2,owners.getCount()); EXPECT_EQ(&b,owners.getOwner(0)->getOperand(0));
    EXPECT_EQ(&a,owners.getOwner(1)->getOperand(0));
    EXPECT_EQ(GeometryContainment::Boundary,containment3);
    for (long i=0;i<proof.getCount();++i) if (proof.getEvidence(i)->isEquivalence()) {
        found=true;
        EXPECT_EQ(&a,proof.getEvidence(i)->getPath().getOperand(0));
        EXPECT_EQ(&b,proof.getEvidence(i)->getEquivalentPath().getOperand(0));
    }
    EXPECT_TRUE(found);
    EXPECT_EQ(GeometryContainment::Outside,containment4);
}

TEST(CsgPointProofTest, DoesNotTransferAcrossDistinctOrUncertainShapes) {
    // 1. Arrange
    SimpleBody sphere; UncertifiedTestBody quadric, opposite;
    sphere.setGeometry(new Sphere(1));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1.000001));
    opposite.setGeometry(new QuadricSurface(Vector3Dd(-1,-1,-1),Vector3Dd(),Vector3Dd(),1));
    CsgBodyOperand a(sphere),b(quadric),c(opposite);
    CsgTree first(CsgOperation::UNION), second(CsgOperation::INTERSECTION);
    ASSERT_TRUE(first.addOperand(a)); ASSERT_TRUE(first.addOperand(b));
    ASSERT_TRUE(second.addOperand(a)); ASSERT_TRUE(second.addOperand(c));
    CsgTree equal(CsgOperation::UNION);
    UncertifiedTestBody same;
    same.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1));
    CsgBodyOperand sameOperand(same);
    ASSERT_TRUE(equal.addOperand(a));
    ASSERT_TRUE(equal.addOperand(sameOperand));

    // Action
    const GeometryContainment containment1 =
        CsgPointClassification::classify(first,Vector3Dd(1,0,0),0.01);
    const GeometryContainment containment2 =
        CsgPointClassification::classify(second,Vector3Dd(1,0,0),0.01);
    const GeometryContainment containment3 =
        CsgPointClassification::classify(equal,Vector3Dd(1,0,0),0);

    // Assert
    EXPECT_EQ(GeometryContainment::Unsupported,containment1);
    EXPECT_EQ(GeometryContainment::Unsupported,containment2);
    EXPECT_EQ(GeometryContainment::Indeterminate,containment3);
}

TEST(CsgPointProofTest, EquivalentLeafRelationKeepsNestedPlacementAndDifferenceParity) {
    // 1. Arrange
    SimpleBody outer, sphere; UncertifiedTestBody quadric;
    outer.setGeometry(new Sphere(2)); sphere.setGeometry(new Sphere(1));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1));
    CsgBodyOperand a(outer),b(sphere),c(quadric);
    CsgTree child(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(child.addOperand(a)); ASSERT_TRUE(child.addOperand(b));
    ASSERT_TRUE(child.addOperand(c));
    CsgPlacedExpression placed(child);
    ASSERT_EQ(AffinePlacementStatus::Valid,placed.setAffinePlacement(
        Matrix4x4d().translation(3,0,0).multiply(Matrix4x4d().scale(2,1,1)),
        Matrix4x4d().scale(0.5,1,1).multiply(Matrix4x4d().translation(-3,0,0))));
    CsgTree root(CsgOperation::UNION); ASSERT_TRUE(root.addOperand(placed));
    CsgPointProof proof;
    bool found=false;
    CsgPointAttribution owners;

    // Action
    const GeometryContainment containment1 =
        CsgPointClassification::classifyWithProof(root,Vector3Dd(5,0,0),0.1,proof);
    const GeometryContainment containment2 =
        CsgPointClassification::classifyWithAttribution(root,Vector3Dd(5,0,0),0.1,owners);

    // Assert
    ASSERT_EQ(GeometryContainment::Boundary,containment1);
    for (long i=0;i<proof.getCount();++i) if (proof.getEvidence(i)->isEquivalence()) {
        found=true;
        const CsgPointWitness& source=proof.getEvidence(i)->getPath();
        const CsgPointWitness& recipient=proof.getEvidence(i)->getEquivalentPath();
        ASSERT_EQ(2,source.getLength()); ASSERT_EQ(2,recipient.getLength());
        EXPECT_EQ(&placed,source.getOperand(0)); EXPECT_EQ(&b,source.getOperand(1));
        EXPECT_EQ(&placed,recipient.getOperand(0)); EXPECT_EQ(&c,recipient.getOperand(1));
        EXPECT_TRUE(source.isReversed()); EXPECT_TRUE(recipient.isReversed());
    }
    EXPECT_TRUE(found);
    ASSERT_EQ(GeometryContainment::Boundary,containment2);
    ASSERT_EQ(2,owners.getCount()); EXPECT_TRUE(owners.getOwner(0)->isReversed());
    EXPECT_TRUE(owners.getOwner(1)->isReversed());
}

TEST(CsgPointProofTest, EquivalentCompositeCanReuseProofWithoutInventingOwners) {
    // 1. Arrange
    SimpleBody sphere; UncertifiedTestBody quadric;
    sphere.setGeometry(new Sphere(1));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1));
    CsgBodyOperand a(sphere),b(quadric);
    CsgTree known(CsgOperation::UNION), unknown(CsgOperation::UNION), root(CsgOperation::UNION);
    ASSERT_TRUE(known.addOperand(a)); ASSERT_TRUE(unknown.addOperand(b));
    ASSERT_TRUE(root.addOperand(unknown)); ASSERT_TRUE(root.addOperand(known));
    CsgPointProof proof;
    bool relation=false;
    CsgPointAttribution owners;
    CsgPointWitness witness;

    // Action
    const bool isSameSolid = known.isSameSolid(unknown);
    const GeometryContainment containment1 =
        CsgPointClassification::classifyWithProof(root,Vector3Dd(1,0,0),0.01,proof);
    const GeometryContainment containment2 =
        CsgPointClassification::classifyWithAttribution(root,Vector3Dd(1,0,0),0.01,owners);
    const GeometryContainment containment3 =
        CsgPointClassification::classifyWithWitness(root,Vector3Dd(1,0,0),0.01,witness);

    // Assert
    ASSERT_TRUE(isSameSolid);
    ASSERT_EQ(GeometryContainment::Boundary,containment1);
    ASSERT_TRUE(proof.isAvailable());
    for (long i=0;i<proof.getCount();++i) if (proof.getEvidence(i)->isEquivalence()) {
        const CsgPointEvidence* fact=proof.getEvidence(i);
        if (fact->getPath().getOperand(0)==&known && fact->getEquivalentPath().getOperand(0)==&unknown) relation=true;
    }
    EXPECT_TRUE(relation);
    EXPECT_EQ(GeometryContainment::Boundary,containment2);
    EXPECT_FALSE(owners.isComplete());
    EXPECT_EQ(GeometryContainment::Boundary,containment3);
    ASSERT_EQ(2,witness.getLength()); EXPECT_EQ(&known,witness.getOperand(0));
    EXPECT_EQ(&a,witness.getOperand(1));
}
