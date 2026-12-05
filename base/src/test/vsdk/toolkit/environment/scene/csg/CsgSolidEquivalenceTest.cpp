#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgCycleTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOpaqueTestExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointAttribution.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPolicyTestOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPolicyTestTree.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayLeafQuery.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

TEST(CsgSolidEquivalenceTest, SpheresSupportPermutationsReflectionsAndRadiusScale) {
    // 1. Arrange
    SimpleBody a,b,nearby;
    a.setGeometry(new Sphere(2)); b.setGeometry(new Sphere(1)); nearby.setGeometry(new Sphere(1));
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1).withVal(1,0,1).withVal(1,1,0);
    const Matrix4x4d placement=Matrix4x4d().translation(3,0,0).multiply(rotation).multiply(Matrix4x4d().scale(2,2,2));
    const Matrix4x4d inverse=Matrix4x4d().scale(0.5,0.5,0.5).multiply(rotation.transpose()).multiply(Matrix4x4d().translation(-3,0,0));
    a.setPosition(Vector3Dd(3,0,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(placement,inverse));
    nearby.setPosition(Vector3Dd(3.00000001,0,0)); nearby.setScale(Vector3Dd(2,2,2));
    CsgBodyOperand aa(a),bb(b),cc(nearby);
    CsgTree difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(difference.addOperand(aa));
    ASSERT_TRUE(difference.addOperand(bb));

    // Action
    const bool isSameSolid1 = aa.isSameSolid(bb);
    const bool isSameSolid2 = bb.isSameSolid(aa);
    const bool isSameSolid3 = aa.isSameSolid(cc);
    const GeometryContainment containment =
        CsgPointClassification::classify(difference,Vector3Dd(5,0,0),0.1);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_FALSE(isSameSolid3);
    EXPECT_EQ(GeometryContainment::Outside,containment);
}

TEST(CsgSolidEquivalenceTest, BoxesSupportTranslatedBoundsAndAffineEdgeReparameterization) {
    // 1. Arrange
    SimpleBody a,b,c,shearA,shearB;
    a.setGeometry(new Box(Vector3Dd(-1,-1,-1),Vector3Dd(1,1,1)));
    b.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(4,4,4)));
    b.setPosition(Vector3Dd(-1,-1,-1)); b.setScale(Vector3Dd(0.5,0.5,0.5));
    c.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(4,4,4)));
    c.setPosition(Vector3Dd(-1+1e-12,-1,-1)); c.setScale(Vector3Dd(0.5,0.5,0.5));
    CsgBodyOperand aa(a),bb(b),cc(c);
    shearA.setGeometry(new Box(Vector3Dd(-1,-2,-3),Vector3Dd(1,2,3)));
    shearB.setGeometry(new Box(Vector3Dd(-0.5,-2,-3),Vector3Dd(0.5,2,3)));
    const Matrix4x4d shear=Matrix4x4d::identityMatrix().withVal(0,1,0.5);
    const Matrix4x4d unshear=Matrix4x4d::identityMatrix().withVal(0,1,-0.5);
    ASSERT_EQ(AffinePlacementStatus::Valid,shearA.setAffinePlacement(shear,unshear));
    ASSERT_EQ(AffinePlacementStatus::Valid,shearB.setAffinePlacement(shear.multiply(Matrix4x4d().scale(2,1,1)),
        Matrix4x4d().scale(0.5,1,1).multiply(unshear)));
    CsgBodyOperand sa(shearA),sb(shearB);

    // Action
    const bool isSameSolid1 = aa.isSameSolid(bb);
    const bool isSameSolid2 = bb.isSameSolid(aa);
    const bool isSameSolid3 = aa.isSameSolid(cc);
    const bool isSameSolid4 = sa.isSameSolid(sb);
    const bool isSameSolid5 = sb.isSameSolid(sa);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_FALSE(isSameSolid3);
    EXPECT_TRUE(isSameSolid4);
    EXPECT_TRUE(isSameSolid5);
}

TEST(CsgSolidEquivalenceTest, HalfSpacesAndQuadricsPreserveSignAndAxisMappings) {
    // 1. Arrange
    SimpleBody ha,hb,hc,qa,qb,qc;
    ha.setGeometry(new PlanarHalfSpace(1,2,0,-3));
    hb.setGeometry(new PlanarHalfSpace(2,-1,0,-3));
    hc.setGeometry(new PlanarHalfSpace(-1,-2,0,3));
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1).withVal(1,0,1).withVal(1,1,0);
    ASSERT_EQ(AffinePlacementStatus::Valid,hb.setAffinePlacement(rotation,rotation.transpose()));
    CsgBodyOperand a(ha),b(hb),c(hc);
    qa.setGeometry(new QuadricSurface(Vector3Dd(1,2,3),Vector3Dd(),Vector3Dd(),-1));
    qb.setGeometry(new QuadricSurface(Vector3Dd(6,3,9),Vector3Dd(),Vector3Dd(),-3));
    qc.setGeometry(new QuadricSurface(Vector3Dd(-1,-2,-3),Vector3Dd(),Vector3Dd(),1));
    ASSERT_EQ(AffinePlacementStatus::Valid,qb.setAffinePlacement(rotation,rotation.transpose()));
    CsgBodyOperand x(qa),y(qb),z(qc);

    // Action
    const bool isSameSolid1 = a.isSameSolid(b);
    const bool isSameSolid2 = b.isSameSolid(a);
    const bool isSameSolid3 = a.isSameSolid(c);
    const bool isSameSolid4 = x.isSameSolid(y);
    const bool isSameSolid5 = y.isSameSolid(x);
    const bool isSameSolid6 = x.isSameSolid(z);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_FALSE(isSameSolid3);
    EXPECT_TRUE(isSameSolid4);
    EXPECT_TRUE(isSameSolid5);
    EXPECT_FALSE(isSameSolid6);
}

TEST(CsgSolidEquivalenceTest, PlacedViewsOfSameExpressionMustHaveSamePlacement) {
    // 1. Arrange
    SimpleBody a; a.setGeometry(new Sphere(1)); CsgBodyOperand leaf(a);
    CsgTree child(CsgOperation::UNION); ASSERT_TRUE(child.addOperand(leaf));
    CsgPlacedExpression first(child), second(child), shifted(child);
    ASSERT_EQ(AffinePlacementStatus::Valid,first.setAffinePlacement(Matrix4x4d().translation(3,0,0),Matrix4x4d().translation(-3,0,0)));
    ASSERT_EQ(AffinePlacementStatus::Valid,second.setAffinePlacement(Matrix4x4d().translation(3,0,0),Matrix4x4d().translation(-3,0,0)));
    ASSERT_EQ(AffinePlacementStatus::Valid,shifted.setAffinePlacement(Matrix4x4d().translation(4,0,0),Matrix4x4d().translation(-4,0,0)));
    CsgTree difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(difference.addOperand(first));
    ASSERT_TRUE(difference.addOperand(second));

    // Action
    const bool isSameSolid1 = first.isSameSolid(second);
    const bool isSameSolid2 = second.isSameSolid(first);
    const bool isSameSolid3 = first.isSameSolid(shifted);
    const GeometryContainment containment =
        CsgPointClassification::classify(difference,Vector3Dd(4,0,0),0.1);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_FALSE(isSameSolid3);
    EXPECT_EQ(GeometryContainment::Outside,containment);
}

TEST(CsgSolidEquivalenceTest, RecognizesEquivalentCrossFamilySolids) {
    // 1. Arrange
    SimpleBody sphere, sphericalQuadric, complement, halfspace, linearQuadric, wrongHalfspace;
    sphere.setGeometry(new Sphere(2));
    sphericalQuadric.setGeometry(new QuadricSurface(Vector3Dd(3,3,3),Vector3Dd(),Vector3Dd(),-12));
    complement.setGeometry(new QuadricSurface(Vector3Dd(-3,-3,-3),Vector3Dd(),Vector3Dd(),12));
    halfspace.setGeometry(new PlanarHalfSpace(1,2,0,-3));
    linearQuadric.setGeometry(new QuadricSurface(Vector3Dd(),Vector3Dd(),Vector3Dd(2,4,0),-6));
    wrongHalfspace.setGeometry(new QuadricSurface(Vector3Dd(),Vector3Dd(),Vector3Dd(-2,-4,0),6));
    CsgBodyOperand a(sphere),b(sphericalQuadric),c(complement),d(halfspace),e(linearQuadric),f(wrongHalfspace);

    // Action
    const bool isSameSolid1 = a.isSameSolid(b);
    const bool isSameSolid2 = b.isSameSolid(a);
    const bool isSameSolid3 = a.isSameSolid(c);
    const bool isSameSolid4 = d.isSameSolid(e);
    const bool isSameSolid5 = e.isSameSolid(d);
    const bool isSameSolid6 = d.isSameSolid(f);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_FALSE(isSameSolid3);
    EXPECT_TRUE(isSameSolid4);
    EXPECT_TRUE(isSameSolid5);
    EXPECT_FALSE(isSameSolid6);
}

TEST(CsgSolidEquivalenceTest, DoesNotEquateRoundedCoincidentBoxEndpoints) {
    // 1. Arrange
    SimpleBody a,b;
    a.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(1,1,1)));
    b.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(0.5,1,1)));
    const double translation=java::Math::scalb(1.0,53);
    a.setPosition(Vector3Dd(translation,0,0)); b.setPosition(Vector3Dd(translation,0,0));
    CsgBodyOperand aa(a),bb(b);

    // Action
    const bool isSameSolid1 = aa.isSameSolid(bb);
    const bool isSameSolid2 = bb.isSameSolid(aa);

    // Assert
    EXPECT_DOUBLE_EQ(translation+1,translation+0.5); // Binary64 endpoints round together.
    EXPECT_FALSE(isSameSolid1);
    EXPECT_FALSE(isSameSolid2);
}

TEST(CsgSolidEquivalenceTest, AxisHalfSpacesAllowDifferentTranslationsAndScales) {
    // 1. Arrange
    SimpleBody a,b,c,d;
    a.setGeometry(new PlanarHalfSpace(1,0,0,-2));
    b.setGeometry(new PlanarHalfSpace(2,0,0,-2));
    c.setGeometry(new PlanarHalfSpace(-2,0,0,2));
    d.setGeometry(new QuadricSurface(Vector3Dd(),Vector3Dd(),Vector3Dd(2,0,0),-2));
    b.setPosition(Vector3Dd(1,9,-4)); c.setPosition(Vector3Dd(1,9,-4));
    d.setPosition(Vector3Dd(1,-3,4));
    CsgBodyOperand aa(a),bb(b),cc(c),dd(d);

    // Action
    const bool isSameSolid1 = aa.isSameSolid(bb);
    const bool isSameSolid2 = bb.isSameSolid(aa);
    const bool isSameSolid3 = aa.isSameSolid(dd);
    const bool isSameSolid4 = dd.isSameSolid(aa);
    const bool isSameSolid5 = aa.isSameSolid(cc);
    b.setPosition(Vector3Dd(1+1e-12,9,-4));
    const bool isSameSolid6 = aa.isSameSolid(bb);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_TRUE(isSameSolid3);
    EXPECT_TRUE(isSameSolid4);
    EXPECT_FALSE(isSameSolid5);
    EXPECT_FALSE(isSameSolid6);
}

TEST(CsgSolidEquivalenceTest, QuadricMixedTermsAndLinearSignsTransformExactly) {
    // 1. Arrange
    SimpleBody a,b,c;
    a.setGeometry(new QuadricSurface(Vector3Dd(1,2,3),Vector3Dd(4,5,6),Vector3Dd(7,8,9),-10));
    b.setGeometry(new QuadricSurface(Vector3Dd(6,3,9),Vector3Dd(-12,18,-15),Vector3Dd(24,-21,27),-30));
    c.setGeometry(new QuadricSurface(Vector3Dd(6,3,9),Vector3Dd(12,18,-15),Vector3Dd(24,-21,27),-30));
    const Matrix4x4d rotation=Matrix4x4d::identityMatrix().withVal(0,0,0).withVal(0,1,-1).withVal(1,0,1).withVal(1,1,0);
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(rotation,rotation.transpose()));
    ASSERT_EQ(AffinePlacementStatus::Valid,c.setAffinePlacement(rotation,rotation.transpose()));
    CsgBodyOperand aa(a),bb(b),cc(c);

    // Action
    const bool isSameSolid1 = aa.isSameSolid(bb);
    const bool isSameSolid2 = bb.isSameSolid(aa);
    const bool isSameSolid3 = aa.isSameSolid(cc);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_FALSE(isSameSolid3);
}

TEST(CsgSolidEquivalenceTest, EllipsoidsSupportExactNonPermutationReparameterization) {
    // 1. Arrange
    SimpleBody a,b,quadric,nearby;
    a.setGeometry(new Sphere(1)); b.setGeometry(new Sphere(1)); nearby.setGeometry(new Sphere(1));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1));
    const Matrix4x4d forwardA=Matrix4x4d().scale(5,5,5), inverseA=Matrix4x4d().scale(0.2,0.2,0.2);
    const Matrix4x4d forwardB=Matrix4x4d::identityMatrix().withVal(0,0,3).withVal(0,1,-4)
        .withVal(1,0,4).withVal(1,1,3).withVal(2,2,5);
    const Matrix4x4d inverseB=Matrix4x4d::identityMatrix().withVal(0,0,0.12).withVal(0,1,0.16)
        .withVal(1,0,-0.16).withVal(1,1,0.12).withVal(2,2,0.2);
    ASSERT_EQ(AffinePlacementStatus::Valid,a.setAffinePlacement(forwardA,inverseA));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(forwardB,inverseB));
    ASSERT_EQ(AffinePlacementStatus::Valid,quadric.setAffinePlacement(forwardB,inverseB));
    nearby.setScale(Vector3Dd(5,5,4.999999));
    CsgBodyOperand aa(a),bb(b),qq(quadric),cc(nearby);

    // Action
    const bool isSameSolid1 = aa.isSameSolid(bb);
    const bool isSameSolid2 = bb.isSameSolid(aa);
    const bool isSameSolid3 = aa.isSameSolid(qq);
    const bool isSameSolid4 = qq.isSameSolid(aa);
    const bool isSameSolid5 = aa.isSameSolid(cc);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_TRUE(isSameSolid3);
    EXPECT_TRUE(isSameSolid4);
    EXPECT_FALSE(isSameSolid5);
}

TEST(CsgSolidEquivalenceTest, AffineBoxesSupportTranslatedLocalOrigins) {
    // 1. Arrange
    SimpleBody a,b,nearby;
    a.setGeometry(new Box(Vector3Dd(-1,-1,-1),Vector3Dd(1,1,1)));
    b.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(2,2,2)));
    nearby.setGeometry(new Box(Vector3Dd(0,0,0),Vector3Dd(2,2,2)));
    const Matrix4x4d shear=Matrix4x4d::identityMatrix().withVal(0,1,0.5);
    const Matrix4x4d unshear=Matrix4x4d::identityMatrix().withVal(0,1,-0.5);
    const Matrix4x4d shifted=Matrix4x4d().translation(-1.5,-1,-1).multiply(shear);
    const Matrix4x4d shiftedInverse=unshear.multiply(Matrix4x4d().translation(1.5,1,1));
    ASSERT_EQ(AffinePlacementStatus::Valid,a.setAffinePlacement(shear,unshear));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(shifted,shiftedInverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,nearby.setAffinePlacement(
        Matrix4x4d().translation(-1.500001,-1,-1).multiply(shear),
        unshear.multiply(Matrix4x4d().translation(1.500001,1,1))));
    CsgBodyOperand aa(a),bb(b),cc(nearby);

    // Action
    const bool isSameSolid1 = aa.isSameSolid(bb);
    const bool isSameSolid2 = bb.isSameSolid(aa);
    const bool isSameSolid3 = aa.isSameSolid(cc);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_FALSE(isSameSolid3);
}

TEST(CsgSolidEquivalenceTest, ObliquePlanesSupportTranslatedReflectedAndShearedFrames) {
    // 1. Arrange
    SimpleBody a,b,quadric,opposite;
    a.setGeometry(new PlanarHalfSpace(1,2,0,-3));
    b.setGeometry(new PlanarHalfSpace(-1,2.5,0,-2));
    quadric.setGeometry(new QuadricSurface(Vector3Dd(),Vector3Dd(),Vector3Dd(-2,5,0),-4));
    opposite.setGeometry(new PlanarHalfSpace(1,-2.5,0,2));
    const Matrix4x4d linear=Matrix4x4d::identityMatrix().withVal(0,0,-1).withVal(0,1,0.5);
    const Matrix4x4d forward=Matrix4x4d().translation(1,0,0).multiply(linear);
    const Matrix4x4d inverse=linear.multiply(Matrix4x4d().translation(-1,0,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(forward,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,quadric.setAffinePlacement(forward,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,opposite.setAffinePlacement(forward,inverse));
    CsgBodyOperand aa(a),bb(b),qq(quadric),cc(opposite);

    // Action
    const bool isSameSolid1 = aa.isSameSolid(bb);
    const bool isSameSolid2 = bb.isSameSolid(aa);
    const bool isSameSolid3 = aa.isSameSolid(qq);
    const bool isSameSolid4 = qq.isSameSolid(aa);
    const bool isSameSolid5 = aa.isSameSolid(cc);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_TRUE(isSameSolid3);
    EXPECT_TRUE(isSameSolid4);
    EXPECT_FALSE(isSameSolid5);
}

TEST(CsgSolidEquivalenceTest, QuadricsAllowGeneralExactAffineReparameterization) {
    // 1. Arrange
    SimpleBody a,b,c,sphere,shiftedQuadric;
    a.setGeometry(new QuadricSurface(Vector3Dd(1,2,3),Vector3Dd(4,5,6),Vector3Dd(7,8,9),-10));
    // F(-u_x + 0.5 u_y + 1,u_y,u_z) in the reflected/sheared frame.
    b.setGeometry(new QuadricSurface(Vector3Dd(1,4.25,3),Vector3Dd(-5,-5,8.5),Vector3Dd(-9,16.5,14),-2));
    c.setGeometry(new QuadricSurface(Vector3Dd(1,4.25,3),Vector3Dd(-5,-5,8.500001),Vector3Dd(-9,16.5,14),-2));
    const Matrix4x4d linear=Matrix4x4d::identityMatrix().withVal(0,0,-1).withVal(0,1,0.5);
    const Matrix4x4d forward=Matrix4x4d().translation(1,0,0).multiply(linear);
    const Matrix4x4d inverse=linear.multiply(Matrix4x4d().translation(-1,0,0));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(forward,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,c.setAffinePlacement(forward,inverse));
    CsgBodyOperand aa(a),bb(b),cc(c);
    sphere.setGeometry(new Sphere(1));
    sphere.setPosition(Vector3Dd(1,0,0));
    shiftedQuadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(-2,0,0),0));
    CsgBodyOperand ss(sphere),qq(shiftedQuadric);

    // Action
    const bool isSameSolid1 = aa.isSameSolid(bb);
    const bool isSameSolid2 = bb.isSameSolid(aa);
    const bool isSameSolid3 = aa.isSameSolid(cc);
    const bool isSameSolid4 = ss.isSameSolid(qq);
    const bool isSameSolid5 = qq.isSameSolid(ss);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_FALSE(isSameSolid3);
    EXPECT_TRUE(isSameSolid4);
    EXPECT_TRUE(isSameSolid5);
}

TEST(CsgSolidEquivalenceTest, IndependentlyBuiltCompositionsPreserveBooleanSemantics) {
    // 1. Arrange
    SimpleBody first, second, third;
    first.setGeometry(new Sphere(1)); second.setGeometry(new Sphere(1));
    third.setGeometry(new Sphere(1));
    second.setPosition(Vector3Dd(4,0,0)); third.setPosition(Vector3Dd(8,0,0));
    CsgBodyOperand a(first), b(second), c(third);
    CsgTree left(CsgOperation::UNION), right(CsgOperation::UNION), wrong(CsgOperation::UNION);
    ASSERT_TRUE(left.addOperand(a)); ASSERT_TRUE(left.addOperand(b));
    ASSERT_TRUE(right.addOperand(b)); ASSERT_TRUE(right.addOperand(a));
    ASSERT_TRUE(wrong.addOperand(a)); ASSERT_TRUE(wrong.addOperand(c));
    CsgTree minusA(CsgOperation::DIFFERENCE), minusB(CsgOperation::DIFFERENCE), minusWrong(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(minusA.addOperand(a));
    ASSERT_TRUE(minusA.addOperand(b));
    ASSERT_TRUE(minusA.addOperand(c));
    ASSERT_TRUE(minusB.addOperand(a));
    ASSERT_TRUE(minusB.addOperand(c));
    ASSERT_TRUE(minusB.addOperand(b));
    ASSERT_TRUE(minusWrong.addOperand(b));
    ASSERT_TRUE(minusWrong.addOperand(a));
    ASSERT_TRUE(minusWrong.addOperand(c));
    CsgPlacedExpression placedA(left), placedB(right), shifted(right);
    const Matrix4x4d p=Matrix4x4d().translation(2,0,0), inv=Matrix4x4d().translation(-2,0,0);
    ASSERT_EQ(AffinePlacementStatus::Valid,placedA.setAffinePlacement(p,inv));
    ASSERT_EQ(AffinePlacementStatus::Valid,placedB.setAffinePlacement(p,inv));
    ASSERT_EQ(AffinePlacementStatus::Valid,shifted.setAffinePlacement(Matrix4x4d().translation(3,0,0),Matrix4x4d().translation(-3,0,0)));
    CsgTree composed(CsgOperation::UNION);
    ASSERT_TRUE(composed.addOperand(left));
    ASSERT_TRUE(composed.addOperand(right));
    CsgPointAttribution owners;

    // Action
    const bool isSameSolid1 = left.isSameSolid(right);
    const bool isSameSolid2 = right.isSameSolid(left);
    const bool isSameSolid3 = left.isSameSolid(wrong);
    const bool isSameSolid4 = minusA.isSameSolid(minusB);
    const bool isSameSolid5 = minusA.isSameSolid(minusWrong);
    const bool isSameSolid6 = placedA.isSameSolid(placedB);
    const bool isSameSolid7 = placedA.isSameSolid(shifted);
    const GeometryContainment containment =
        CsgPointClassification::classifyWithAttribution(composed,Vector3Dd(1,0,0),0.01,owners);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_FALSE(isSameSolid3);
    EXPECT_TRUE(isSameSolid4);
    EXPECT_FALSE(isSameSolid5);
    EXPECT_TRUE(isSameSolid6);
    EXPECT_FALSE(isSameSolid7);
    EXPECT_EQ(GeometryContainment::Boundary,containment);
    ASSERT_EQ(2,owners.getCount());
    EXPECT_EQ(&left,owners.getOwner(0)->getOperand(0));
    EXPECT_EQ(&a,owners.getOwner(0)->getOperand(1));
    EXPECT_EQ(&right,owners.getOwner(1)->getOperand(0));
    EXPECT_EQ(&a,owners.getOwner(1)->getOperand(1));
}

TEST(CsgSolidEquivalenceTest, DoesNotDeclareCyclicExpressionsEquivalent) {
    // 1. Arrange
    CsgCycleTestOperand a,b;
    CsgPlacedExpression first(a), second(b);
    CsgTree root(CsgOperation::UNION);
    ASSERT_TRUE(root.addOperand(first));

    // Action
    const bool isSameSolid1 = first.isSameSolid(second);
    const bool isSameSolid2 = second.isSameSolid(first);
    const GeometryContainment containment = CsgPointClassification::classify(root,Vector3Dd(),0.1);

    // Assert
    EXPECT_FALSE(isSameSolid1);
    EXPECT_FALSE(isSameSolid2);
    EXPECT_EQ(GeometryContainment::InvalidInput,containment);
}

TEST(CsgSolidEquivalenceTest, DoesNotIgnoreUnknownScenePolicy) {
    // 1. Arrange
    SimpleBody sphere; sphere.setGeometry(new Sphere(1));
    CsgBodyOperand leaf(sphere);
    CsgTree child(CsgOperation::UNION); ASSERT_TRUE(child.addOperand(leaf));
    CsgPolicyTestOperand normal(child,false), inverted(child,true);
    CsgTree first(CsgOperation::UNION), second(CsgOperation::UNION);
    ASSERT_TRUE(first.addOperand(normal)); ASSERT_TRUE(second.addOperand(inverted));
    CsgRayLeafBatch leaves;

    // Action
    const bool isSameSolid1 = first.isSameSolid(second);
    const bool isSameSolid2 = second.isSameSolid(first);
    const GeometryContainment containment = CsgPointClassification::classify(first,Vector3Dd(),0.1);
    const RaySolidQueryStatus status = CsgRayLeafQuery::query(first,
        Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(0,10),leaves);

    // Assert
    EXPECT_FALSE(isSameSolid1);
    EXPECT_FALSE(isSameSolid2);
    EXPECT_EQ(GeometryContainment::Unsupported,containment);
    EXPECT_EQ(RaySolidQueryStatus::Unsupported,status);
    EXPECT_EQ(0,leaves.size());
}

TEST(CsgSolidEquivalenceTest, SceneSubclassMustOptIntoStructuralTraversal) {
    // 1. Arrange
    SimpleBody sphere; sphere.setGeometry(new Sphere(1)); CsgBodyOperand leaf(sphere);
    CsgPolicyTestTree custom;
    CsgTree root(CsgOperation::UNION);
    CsgRayLeafBatch leaves;

    // Action
    const bool operandAdded1 = custom.addOperand(leaf);

    // Assert
    ASSERT_TRUE(operandAdded1);

    // Action
    const bool operandAdded2 = root.addOperand(custom);

    // Assert
    ASSERT_TRUE(operandAdded2);
    EXPECT_FALSE(custom.isStructuralTraversalSafe());

    // Action
    const GeometryContainment containment = CsgPointClassification::classify(root,Vector3Dd(),0.1);
    const RaySolidQueryStatus status = CsgRayLeafQuery::query(root,
        Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(0,10),leaves);

    // Assert
    EXPECT_EQ(GeometryContainment::Unsupported,containment);
    EXPECT_EQ(RaySolidQueryStatus::Unsupported,status);
}

TEST(CsgSolidEquivalenceTest, OpaqueExpressionMustOptIntoTraversal) {
    // 1. Arrange
    SimpleBody sphere; sphere.setGeometry(new Sphere(1)); CsgBodyOperand leaf(sphere);
    CsgOpaqueTestExpression opaque(leaf); CsgPlacedExpression wrapped(opaque);
    CsgTree root(CsgOperation::UNION); ASSERT_TRUE(root.addOperand(wrapped));
    CsgRayLeafBatch leaves;

    // Action
    const GeometryContainment containment = CsgPointClassification::classify(root,Vector3Dd(),0.1);
    const RaySolidQueryStatus status = CsgRayLeafQuery::query(root,
        Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0)),RayCrossingQuery(0,10),leaves);

    // Assert
    EXPECT_EQ(GeometryContainment::Unsupported,containment);
    EXPECT_EQ(RaySolidQueryStatus::Unsupported,status);
    EXPECT_EQ(0,leaves.size());
}

TEST(CsgSolidEquivalenceTest, AssociatesAndDeduplicatesBooleanSolidSets) {
    // 1. Arrange
    SimpleBody one,two,three;
    one.setGeometry(new Sphere(1)); two.setGeometry(new Sphere(1));
    three.setGeometry(new Sphere(1));
    two.setPosition(Vector3Dd(4,0,0)); three.setPosition(Vector3Dd(8,0,0));
    CsgBodyOperand a(one),b(two),c(three);
    CsgTree inner(CsgOperation::UNION), flat(CsgOperation::UNION), nested(CsgOperation::UNION);
    ASSERT_TRUE(inner.addOperand(c)); ASSERT_TRUE(inner.addOperand(b));
    ASSERT_TRUE(flat.addOperand(a)); ASSERT_TRUE(flat.addOperand(b));
    ASSERT_TRUE(flat.addOperand(c));
    ASSERT_TRUE(nested.addOperand(inner)); ASSERT_TRUE(nested.addOperand(a));
    ASSERT_TRUE(nested.addOperand(a));
    CsgTree innerI(CsgOperation::INTERSECTION), flatI(CsgOperation::INTERSECTION), nestedI(CsgOperation::INTERSECTION);
    ASSERT_TRUE(innerI.addOperand(c));
    ASSERT_TRUE(innerI.addOperand(b));
    ASSERT_TRUE(flatI.addOperand(a));
    ASSERT_TRUE(flatI.addOperand(b));
    ASSERT_TRUE(flatI.addOperand(c));
    ASSERT_TRUE(nestedI.addOperand(innerI));
    ASSERT_TRUE(nestedI.addOperand(a));
    ASSERT_TRUE(nestedI.addOperand(a));
    CsgTree minusFlat(CsgOperation::DIFFERENCE), minusUnion(CsgOperation::DIFFERENCE), wrong(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(minusFlat.addOperand(a));
    ASSERT_TRUE(minusFlat.addOperand(b));
    ASSERT_TRUE(minusFlat.addOperand(c));
    ASSERT_TRUE(minusUnion.addOperand(a));
    ASSERT_TRUE(minusUnion.addOperand(inner));
    ASSERT_TRUE(wrong.addOperand(b));
    ASSERT_TRUE(wrong.addOperand(a));
    ASSERT_TRUE(wrong.addOperand(c));
    CsgPlacedExpression translated(inner);
    ASSERT_EQ(AffinePlacementStatus::Valid,translated.setAffinePlacement(Matrix4x4d().translation(1,0,0),Matrix4x4d().translation(-1,0,0)));
    CsgTree different(CsgOperation::UNION);
    ASSERT_TRUE(different.addOperand(a));
    ASSERT_TRUE(different.addOperand(translated));

    // Action
    const bool isSameSolid1 = flat.isSameSolid(nested);
    const bool isSameSolid2 = nested.isSameSolid(flat);
    const bool isSameSolid3 = flatI.isSameSolid(nestedI);
    const bool isSameSolid4 = minusFlat.isSameSolid(minusUnion);
    const bool isSameSolid5 = minusFlat.isSameSolid(wrong);
    const bool isSameSolid6 = flat.isSameSolid(different);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_TRUE(isSameSolid3);
    EXPECT_TRUE(isSameSolid4);
    EXPECT_FALSE(isSameSolid5);
    EXPECT_FALSE(isSameSolid6);
}

TEST(CsgSolidEquivalenceTest, DyadicCertificatesHandleUnrepresentableAffineIntermediates) {
    // 1. Arrange
    SimpleBody planeA,planeB,quadricA,quadricB,sphere,translatedQuadric,nearby,nearbyQuadric;
    planeA.setGeometry(new PlanarHalfSpace(0,1,0,-1));
    planeB.setGeometry(new PlanarHalfSpace(0,1,0.1,-1));
    quadricA.setGeometry(new QuadricSurface(Vector3Dd(),Vector3Dd(0,0,1),Vector3Dd(),0));
    quadricB.setGeometry(new QuadricSurface(Vector3Dd(0,0,0.1),Vector3Dd(0,0,1),Vector3Dd(),0));
    nearbyQuadric.setGeometry(new QuadricSurface(Vector3Dd(0,0,java::Math::nextAfter(0.1,1)),Vector3Dd(0,0,1),Vector3Dd(),0));
    sphere.setGeometry(new Sphere(1));
    translatedQuadric.setGeometry(new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(0,0,2),0));
    nearby.setGeometry(new PlanarHalfSpace(0,1,java::Math::nextAfter(0.1,1),-1));
    const Matrix4x4d linear=Matrix4x4d::identityMatrix().withVal(0,1,0.1).withVal(1,2,0.1);
    const Matrix4x4d inverse=Matrix4x4d::identityMatrix().withVal(0,1,-0.1).withVal(0,2,0.01).withVal(1,2,-0.1);
    ASSERT_EQ(AffinePlacementStatus::Valid,planeB.setAffinePlacement(linear,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,quadricB.setAffinePlacement(linear,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,nearbyQuadric.setAffinePlacement(linear,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,nearby.setAffinePlacement(linear,inverse));
    ASSERT_EQ(AffinePlacementStatus::Valid,sphere.setAffinePlacement(linear,inverse));
    const Matrix4x4d shifted=Matrix4x4d().translation(0,0.1,1).multiply(linear);
    const Matrix4x4d shiftedInverse=inverse.multiply(Matrix4x4d().translation(0,-0.1,-1));
    ASSERT_EQ(AffinePlacementStatus::Valid,translatedQuadric.setAffinePlacement(shifted,shiftedInverse));
    CsgBodyOperand pa(planeA),pb(planeB),qa(quadricA),qb(quadricB),s(sphere),q(translatedQuadric),n(nearby),nq(nearbyQuadric);

    // Action
    const bool isSameSolid1 = pa.isSameSolid(pb);
    const bool isSameSolid2 = pb.isSameSolid(pa);
    const bool isSameSolid3 = pa.isSameSolid(n);
    const bool isSameSolid4 = qa.isSameSolid(qb);
    const bool isSameSolid5 = qb.isSameSolid(qa);
    const bool isSameSolid6 = qa.isSameSolid(nq);
    const bool isSameSolid7 = s.isSameSolid(q);
    const bool isSameSolid8 = q.isSameSolid(s);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_FALSE(isSameSolid3);
    EXPECT_TRUE(isSameSolid4);
    EXPECT_TRUE(isSameSolid5);
    EXPECT_FALSE(isSameSolid6);
    EXPECT_TRUE(isSameSolid7);
    EXPECT_TRUE(isSameSolid8);
}

TEST(CsgSolidEquivalenceTest, DyadicGramHandlesRoundedRadiusProducts) {
    // 1. Arrange
    SimpleBody a,b,nearby;
    a.setGeometry(new Sphere(0.1)); b.setGeometry(new Sphere(0.1));
    nearby.setGeometry(new Sphere(java::Math::nextAfter(0.1,1)));
    const Matrix4x4d forwardA=Matrix4x4d().scale(5,5,5), inverseA=Matrix4x4d().scale(0.2,0.2,0.2);
    const Matrix4x4d forwardB=Matrix4x4d::identityMatrix().withVal(0,0,3).withVal(0,1,-4)
        .withVal(1,0,4).withVal(1,1,3).withVal(2,2,5);
    const Matrix4x4d inverseB=Matrix4x4d::identityMatrix().withVal(0,0,0.12).withVal(0,1,0.16)
        .withVal(1,0,-0.16).withVal(1,1,0.12).withVal(2,2,0.2);
    ASSERT_EQ(AffinePlacementStatus::Valid,a.setAffinePlacement(forwardA,inverseA));
    ASSERT_EQ(AffinePlacementStatus::Valid,b.setAffinePlacement(forwardB,inverseB));
    ASSERT_EQ(AffinePlacementStatus::Valid,nearby.setAffinePlacement(forwardB,inverseB));
    CsgBodyOperand aa(a),bb(b),cc(nearby);

    // Action
    const bool isSameSolid1 = aa.isSameSolid(bb);
    const bool isSameSolid2 = bb.isSameSolid(aa);
    const bool isSameSolid3 = aa.isSameSolid(cc);

    // Assert
    EXPECT_TRUE(isSameSolid1);
    EXPECT_TRUE(isSameSolid2);
    EXPECT_FALSE(isSameSolid3);
}
