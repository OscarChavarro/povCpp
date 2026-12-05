#include <cmath>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgPointWitness.h"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"

namespace {

class CertifiedContainmentSampler {
public:
    // Signs of the local implicit description at ball samples: -1 inside, +1 outside.
    static long double boxValue(const long double p[3]) {
        long double value = -1e300L;
        for (int i = 0; i < 3; ++i) {
            const long double d = std::fabs(p[i]) - 1.0L;
            if (d > value) value = d;
        }
        return value;
    }
    static long double halfSpaceValue(const long double p[3]) { return p[0] + 2.0L*p[1] - p[2] - 0.5L; }
    static long double ellipsoidValue(const long double p[3]) {
        return 0.25L*p[0]*p[0] + p[1]*p[1] + p[2]*p[2] + 0.5L*p[0]*p[1] - 1.0L;
    }
    static long double value(int family, const long double p[3]) {
        return family == 0 ? boxValue(p) : family == 1 ? halfSpaceValue(p) : ellipsoidValue(p);
    }
    static void local(const Matrix4x4d& inverse, const Vector3Dd& world, long double out[3]) {
        for (int i = 0; i < 3; ++i) {
            out[i] = inverse.get(i,3);
            out[i] += (long double)inverse.get(i,0)*world.x() + (long double)inverse.get(i,1)*world.y() +
                (long double)inverse.get(i,2)*world.z();
        }
    }
    // Returns -1/+1 when every sample has that sign, 0 when both appear.
    static int sampleSign(int family, const Matrix4x4d& inverse, const Vector3Dd& centre, double radius) {
        bool negative = false, positive = false;
        const int count = 96;
        for (int shell = 0; shell <= 2; ++shell) {
            const double r = radius * shell / 2.0;
            for (int k = 0; k < count; ++k) {
                const double z = 1.0 - (2.0*k + 1.0)/count;
                const double ring = std::sqrt(1.0 - z*z);
                const double angle = 2.399963229728653 * k;
                const Vector3Dd q = centre.add(Vector3Dd(ring*std::cos(angle), ring*std::sin(angle), z).multiply(r));
                long double p[3];
                local(inverse, q, p);
                const long double v = value(family, p);
                if (v < 0) negative = true;
                if (v > 0) positive = true;
                if (shell == 0) break;
            }
        }
        return negative && positive ? 0 : negative ? -1 : 1;
    }
};

}

/*
Certified containment for the basic solid families (stage F-1). Expected
results come from independent closed-form distances; placed cases are also
checked for soundness by sampling the world tolerance ball in long double.
*/
TEST(CertifiedContainmentTest, BoxUsesEuclideanDistanceToItsBoundary) {
    // 1. Arrange
    Box box(Vector3Dd(-1,-1,-1), Vector3Dd(1,1,1));

    // Action
    const GeometryContainment containment1 = box.classifyPointCertified(Vector3Dd(0,0,0), 0.5);
    const GeometryContainment containment2 = box.classifyPointCertified(Vector3Dd(0.95,0,0), 0.1);
    const GeometryContainment containment3 = box.classifyPointCertified(Vector3Dd(1.05,0,0), 0.1);
    const GeometryContainment containment4 = box.classifyPointCertified(Vector3Dd(1.2,0,0), 0.1);
    // Corner region: distance sqrt(2)*0.06 = 0.0849 and sqrt(2)*0.08 = 0.1131.
    const GeometryContainment containment5 =
        box.classifyPointCertified(Vector3Dd(1.06,1.06,0), 0.1);
    const GeometryContainment containment6 =
        box.classifyPointCertified(Vector3Dd(1.08,1.08,0), 0.1);
    // A point exactly on a face is a boundary at zero tolerance.
    const GeometryContainment containment7 = box.classifyPointCertified(Vector3Dd(1,0.5,0), 0);
    const GeometryContainment containment8 = box.classifyPointCertified(Vector3Dd(0.5,0.5,0), 0);
    const GeometryContainment containment9 = box.classifyPointCertified(Vector3Dd(0,0,0), -1);
    // The plain query delegates to the same certificate for positive tolerance.
    const GeometryContainment containment10 = box.classifyPoint(Vector3Dd(1.08,1.08,0), 0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Boundary, containment3);
    EXPECT_EQ(GeometryContainment::Outside, containment4);
    EXPECT_EQ(GeometryContainment::Boundary, containment5);
    EXPECT_EQ(GeometryContainment::Outside, containment6);
    EXPECT_EQ(GeometryContainment::Boundary, containment7);
    EXPECT_EQ(GeometryContainment::Inside, containment8);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment9);
    EXPECT_EQ(GeometryContainment::Outside, containment10);
}

TEST(CertifiedContainmentTest, HalfSpaceNormalizesItsCoefficients) {
    // 1. Arrange
    PlanarHalfSpace half(2,0,0,-2); // x <= 1
    PlanarHalfSpace oblique(1,1,0,0); // distance (x+y)/sqrt(2)

    // Action
    const GeometryContainment containment1 = half.classifyPointCertified(Vector3Dd(0.8,5,5), 0.1);
    const GeometryContainment containment2 = half.classifyPointCertified(Vector3Dd(1.05,0,0), 0.1);
    const GeometryContainment containment3 = half.classifyPointCertified(Vector3Dd(0.95,0,0), 0.1);
    const GeometryContainment containment4 = half.classifyPointCertified(Vector3Dd(1.2,0,0), 0.1);
    const GeometryContainment containment5 =
        oblique.classifyPointCertified(Vector3Dd(0.1,0,0), 0.1);
    const GeometryContainment containment6 =
        oblique.classifyPointCertified(Vector3Dd(0.1,0.1,0), 0.1);
    const GeometryContainment containment7 =
        PlanarHalfSpace(0,0,0,1).classifyPointCertified(Vector3Dd(), 0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Boundary, containment3);
    EXPECT_EQ(GeometryContainment::Outside, containment4);
    EXPECT_EQ(GeometryContainment::Boundary, containment5);
    EXPECT_EQ(GeometryContainment::Outside, containment6);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment7);
}

TEST(CertifiedContainmentTest, QuadricProvesSidesAndSignChangesOnly) {
    // 1. Arrange
    // x^2/4 + y^2 + z^2 <= 1: semi-axes 2, 1, 1.
    QuadricSurface ellipsoid(Vector3Dd(0.25,1,1), Vector3Dd(), Vector3Dd(), -1);
    // A saddle with a mixed term: xy <= 1.
    QuadricSurface saddle(Vector3Dd(), Vector3Dd(1,0,0), Vector3Dd(), -1);
    // A tangent-only contact (x^2 <= 0) has no sign change and is not claimed.
    QuadricSurface slab(Vector3Dd(1,0,0), Vector3Dd(), Vector3Dd(), 0);

    // Action
    const GeometryContainment containment1 = ellipsoid.classifyPointCertified(Vector3Dd(), 0.5);
    const GeometryContainment containment2 =
        ellipsoid.classifyPointCertified(Vector3Dd(2.05,0,0), 0.1);
    const GeometryContainment containment3 =
        ellipsoid.classifyPointCertified(Vector3Dd(0,0.95,0), 0.1);
    const GeometryContainment containment4 =
        ellipsoid.classifyPointCertified(Vector3Dd(2.3,0,0), 0.1);
    const GeometryContainment containment5 =
        ellipsoid.classifyPointCertified(Vector3Dd(0,1.5,0), 0.1);
    // Zero tolerance: sides are proven by the sign of F; the surface itself is not.
    const GeometryContainment containment6 =
        ellipsoid.classifyPointCertified(Vector3Dd(1.9,0,0), 0);
    const GeometryContainment containment7 = ellipsoid.classifyPointCertified(Vector3Dd(2,0,0), 0);
    const GeometryContainment containment8 = saddle.classifyPointCertified(Vector3Dd(1,1,0), 0.01);
    const GeometryContainment containment9 = saddle.classifyPointCertified(Vector3Dd(-1,1,0), 0.1);
    const GeometryContainment containment10 = slab.classifyPointCertified(Vector3Dd(0.01,0,0), 0.1);
    const GeometryContainment containment11 = slab.classifyPointCertified(Vector3Dd(0.5,0,0), 0.1);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Boundary, containment3);
    EXPECT_EQ(GeometryContainment::Outside, containment4);
    EXPECT_EQ(GeometryContainment::Outside, containment5);
    EXPECT_EQ(GeometryContainment::Inside, containment6);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment7);
    EXPECT_EQ(GeometryContainment::Boundary, containment8);
    EXPECT_EQ(GeometryContainment::Inside, containment9);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment10);
    EXPECT_EQ(GeometryContainment::Outside, containment11);
}

TEST(CertifiedContainmentTest, PlacedFamiliesAreSoundUnderShearReflectionAndRotation) {
    // 1. Arrange
    Box box(Vector3Dd(-1,-1,-1), Vector3Dd(1,1,1));
    PlanarHalfSpace half(1,2,-1,-0.5);
    QuadricSurface ellipsoid(Vector3Dd(0.25,1,1), Vector3Dd(0.5,0,0), Vector3Dd(), -1);
    const Geometry* geometries[3] = {&box, &half, &ellipsoid};
    const Matrix4x4d placements[3] = {
        Matrix4x4d().translation(1,-2,0.5).multiply(Matrix4x4d().scale(3,0.5,1.5)),
        Matrix4x4d().translation(-1,0,2).multiply(Matrix4x4d::identityMatrix().withVal(0,1,0.75)
            .multiply(Matrix4x4d().scale(-1,2,1))),
        Matrix4x4d().axisRotation(0.7, 1, 2, 3).multiply(Matrix4x4d().scale(2,1,0.25))
    };
    int definite = 0, total = 0;

    // Action / Assert
    for (int family = 0; family < 3; ++family) {
        for (int placement = 0; placement < 3; ++placement) {
            SimpleBody body;
            body.setGeometryReference(const_cast<Geometry*>(geometries[family]));
            const Matrix4x4d inverse = placements[placement].inverse();
            ASSERT_EQ(AffinePlacementStatus::Valid, body.setAffinePlacement(placements[placement], inverse));
            for (int step = -40; step <= 40; ++step) {
                const Vector3Dd local(0.05*step, 0.3, -0.2);
                const Vector3Dd world = placements[placement].multiply(local);
                for (int t = 0; t < 2; ++t) {
                    const double tolerance = t == 0 ? 0.05 : 0.2;
                    const GeometryContainment result = body.classifyPointCertified(world, tolerance);
                    ++total;
                    if (result == GeometryContainment::Indeterminate) continue;
                    ASSERT_NE(GeometryContainment::Unsupported, result);
                    ASSERT_NE(GeometryContainment::InvalidInput, result);
                    ++definite;
                    const int sign = CertifiedContainmentSampler::sampleSign(family, inverse, world, tolerance);
                    if (result == GeometryContainment::Inside) { EXPECT_EQ(-1, sign) << family << " " << placement << " " << step; }
                    if (result == GeometryContainment::Outside) { EXPECT_EQ(1, sign) << family << " " << placement << " " << step; }
                }
            }
        }
    }

    // Assert
    // The certificates must decide most of the sweep, not merely stay sound.
    EXPECT_GT(definite, total * 3 / 4);
}

TEST(CertifiedContainmentTest, AnisotropicBoxUsesTheTightAxisEnclosure) {
    // 1. Arrange
    Box box(2,2,2); // [-1,1]^3
    SimpleBody body;
    body.setGeometryReference(&box);
    body.setPosition(Vector3Dd(10,0,0));
    body.setScale(Vector3Dd(-2,3,1)); // world x in [8,12], y in [-3,3]

    // Action
    // World distance 0.15 from the x face. The enclosing local ball would have
    // radius about 0.117 against a local distance 0.075; the axis box is exact.
    const GeometryContainment containment1 = body.classifyPointCertified(Vector3Dd(7.85,0,0), 0.1);
    const GeometryContainment containment2 = body.classifyPointCertified(Vector3Dd(8.15,0,0), 0.1);
    const GeometryContainment containment3 = body.classifyPointCertified(Vector3Dd(8.05,0,0), 0.1);
    // The inner local ball has radius tolerance/3 = 0.02 against a local face
    // distance 0.025; two certified world samples still prove the boundary.
    const GeometryContainment containment4 =
        body.classifyPointCertified(Vector3Dd(12.05,0,0), 0.06);
    const GeometryContainment containment5 =
        body.classifyPointCertified(Vector3Dd(12.07,0,0), 0.06);

    // Assert
    EXPECT_EQ(GeometryContainment::Outside, containment1);
    EXPECT_EQ(GeometryContainment::Inside, containment2);
    EXPECT_EQ(GeometryContainment::Boundary, containment3);
    EXPECT_EQ(GeometryContainment::Boundary, containment4);
    EXPECT_EQ(GeometryContainment::Outside, containment5);
}

TEST(CertifiedContainmentTest, CsgLeavesOfEveryBasicFamilyAreCertified) {
    // 1. Arrange
    SimpleBody block, cut, rounded;
    block.setGeometry(new Box(Vector3Dd(-1,-1,-1), Vector3Dd(1,1,1)));
    cut.setGeometry(new PlanarHalfSpace(0,0,-1,0)); // z >= 0
    rounded.setGeometry(new QuadricSurface(Vector3Dd(1,1,1), Vector3Dd(), Vector3Dd(), -2.25));
    rounded.setScale(Vector3Dd(1,1,0.5));
    CsgBodyOperand a(block), b(cut), c(rounded);
    CsgTree root(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(root.addOperand(a)); ASSERT_TRUE(root.addOperand(b));
    CsgPointWitness witness;
    CsgTree both(CsgOperation::INTERSECTION);
    ASSERT_TRUE(both.addOperand(a));
    ASSERT_TRUE(both.addOperand(c));

    // Action
    const GeometryContainment containment1 =
        CsgPointClassification::classify(root, Vector3Dd(0,0,-0.5), 0.1);
    const GeometryContainment containment2 =
        CsgPointClassification::classify(root, Vector3Dd(0,0,0.5), 0.1);
    const GeometryContainment containment3 =
        CsgPointClassification::classifyWithWitness(root, Vector3Dd(0,0,0.02), 0.05, witness);
    // The scaled quadric reaches z = 0.75 on the axis; the box reaches z = 1.
    const GeometryContainment containment4 =
        CsgPointClassification::classify(both, Vector3Dd(0,0,0.76), 0.05);
    const GeometryContainment containment5 =
        CsgPointClassification::classify(both, Vector3Dd(0,0,0.9), 0.05);
    const GeometryContainment containment6 =
        CsgPointClassification::classify(both, Vector3Dd(0,0,0.5), 0.05);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Outside, containment2);
    EXPECT_EQ(GeometryContainment::Boundary, containment3);
    ASSERT_EQ(1, witness.getLength());
    EXPECT_EQ(&b, witness.getOperand(0));
    EXPECT_TRUE(witness.isReversed());
    EXPECT_EQ(GeometryContainment::Boundary, containment4);
    EXPECT_EQ(GeometryContainment::Outside, containment5);
    EXPECT_EQ(GeometryContainment::Inside, containment6);
}
