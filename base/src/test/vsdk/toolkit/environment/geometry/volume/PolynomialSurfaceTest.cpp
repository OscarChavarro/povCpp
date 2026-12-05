#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/volume/ImplicitSolidTestFactory.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"

TEST(PolynomialSurfaceTest, TermIndicesFollowPovRayOrderAndRoundTrip) {
    // Assert
    EXPECT_EQ(PolynomialSurface::getTermIndex(4, 4, 0, 0), 0);
    EXPECT_EQ(PolynomialSurface::getTermIndex(4, 1, 3, 0), 10);
    EXPECT_EQ(PolynomialSurface::getTermIndex(4, 0, 0, 0), 34);
    EXPECT_EQ(PolynomialSurface::getTermIndex(2, 1, 1, 1), -1);
    EXPECT_EQ(PolynomialSurface::getTermIndex(3, -1, 0, 0), -1);
    for (int order = PolynomialSurface::MINIMUM_ORDER; order <= PolynomialSurface::MAXIMUM_ORDER; ++order) {
        for (int i = 0; i < PolynomialSurface::getTermCount(order); ++i) {
            int x, y, z, w;
            PolynomialSurface::getTermPowers(order, i, x, y, z, w);
            EXPECT_EQ(x + y + z + w, order);
            EXPECT_EQ(PolynomialSurface::getTermIndex(order, x, y, z), i);
        }
    }

    // Action / Assert
    EXPECT_THROW(PolynomialSurface(1, false), java::IllegalArgumentException);
    EXPECT_THROW(PolynomialSurface(8, false), java::IllegalArgumentException);
}

TEST(PolynomialSurfaceTest, RayPolynomialsReproduceTheFieldAlongTheRay) {
    // 1. Arrange
    PolynomialSurface quartic(4, false);
    for (int i = 0; i < 35; ++i) quartic.getCoefficients()[i] = 0.25*((i*7)%11) - 1.0;
    const Vector3Dd origin(0.3, -0.7, 1.1), direction(0.48, 0.6, 0.64);
    double special[5], general[5];
    quartic.getQuarticRayPolynomial(origin, direction, special);
    quartic.getRayPolynomial(origin, direction, general, 0.0);

    // Action / Assert
    for (double t = -2; t <= 2; t += 0.5) {
        const double expected = quartic.evaluate(origin.add(direction.multiply(t)));
        EXPECT_NEAR(ImplicitSolidTestFactory::evaluateUnivariate(special, 4, t), expected, 1e-9*(1 + std::fabs(expected)));
        EXPECT_NEAR(ImplicitSolidTestFactory::evaluateUnivariate(general, 4, t), expected, 1e-9*(1 + std::fabs(expected)));
    }
}

TEST(PolynomialSurfaceTest, TorusCrossingsClassificationAndDetail) {
    // Action / Assert
    for (int sturm = 0; sturm < 2; ++sturm) {
        const PolynomialSurface solid = ImplicitSolidTestFactory::createTorus(sturm != 0);
        const Ray ray = Ray::fromAffine(Vector3Dd(-5, 0, 0), Vector3Dd(2, 0, 0));
        const RayCrossingQuery query(0, java::Double::POSITIVE_INFINITY);
        RayCrossingTestCollector crossings;
        ASSERT_EQ(solid.emitRayCrossings(ray, query, crossings), RayCrossingSupport::Supported);
        ASSERT_EQ(crossings.roots.size(), 4);
        const double expected[4] = {1.25, 1.75, 3.25, 3.75};
        for (int i = 0; i < 4; ++i) {
            EXPECT_NEAR(crossings.roots.get(i), expected[i], 1e-9);
            EXPECT_EQ(crossings.kinds.get(i), i % 2 == 0 ? RayCrossingKind::Entering : RayCrossingKind::Leaving);
        }
        RaySolidClassification classification;
        ASSERT_EQ(solid.classifyRay(ray, query, classification), RaySolidQueryStatus::Supported);
        ASSERT_EQ(classification.boundaries.size(), 4);
        ASSERT_EQ(classification.insideSegments.size(), 5);
        for (int i = 0; i < 5; ++i) EXPECT_EQ(classification.insideSegments.get(i), i % 2 == 1);

        RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
        RayBoundary boundary;
        ASSERT_EQ(solid.queryFirstHit(ray, query, &hit, &boundary), RayFirstHitStatus::Hit);
        EXPECT_NEAR(boundary.t, 1.25, 1e-9);
        EXPECT_NEAR(hit.point.x(), -2.5, 1e-9);
        EXPECT_NEAR(hit.normal.x(), -1, 1e-9);
        EXPECT_EQ(solid.queryFirstHit(Ray(Vector3Dd(0, 0, 5), Vector3Dd(0, 0, -1)), query, nullptr),
            RayFirstHitStatus::Miss);
    }
}

TEST(PolynomialSurfaceTest, CertifiedContainmentAndUnboundedBounds) {
    // 1. Arrange
    const PolynomialSurface solid = ImplicitSolidTestFactory::createTorus(false);
    GeometryBounds bounds;
    solid.getBounds(bounds);

    // Action
    const GeometryContainment containment1 = solid.classifyPointCertified(Vector3Dd(2, 0, 0), 0.1);
    const GeometryContainment containment2 = solid.classifyPointCertified(Vector3Dd(0, 0, 0), 0.1);
    const GeometryContainment containment3 =
        solid.classifyPointCertified(Vector3Dd(2.5, 0, 0), 0.01);
    const GeometryContainment containment4 = solid.classifyPoint(Vector3Dd(0, 2, 0.2), 0);
    const GeometryContainment containment5 =
        solid.classifyBoxCertified(Vector3Dd(0, 0, 3), Vector3Dd(0.5, 0.5, 0.5));

    // Assert
    EXPECT_EQ(containment1, GeometryContainment::Inside);
    EXPECT_EQ(containment2, GeometryContainment::Outside);
    EXPECT_EQ(containment3, GeometryContainment::Boundary);
    EXPECT_EQ(containment4, GeometryContainment::Inside);
    EXPECT_EQ(containment5, GeometryContainment::Outside);
    EXPECT_EQ(bounds.getKind(), GeometryBounds::Kind::Unbounded);
}

TEST(PolynomialSurfaceTest, SexticUsesTheGeneralExpansion) {
    // 1. Arrange
    // |p|^6 - 1: the unit sphere written as an order 6 polynomial.
    PolynomialSurface solid(6, false);
    double* a = solid.getCoefficients();
    a[PolynomialSurface::getTermIndex(6, 6, 0, 0)] = 1;
    a[PolynomialSurface::getTermIndex(6, 0, 6, 0)] = 1;
    a[PolynomialSurface::getTermIndex(6, 0, 0, 6)] = 1;
    a[PolynomialSurface::getTermIndex(6, 4, 2, 0)] = 3;
    a[PolynomialSurface::getTermIndex(6, 4, 0, 2)] = 3;
    a[PolynomialSurface::getTermIndex(6, 2, 4, 0)] = 3;
    a[PolynomialSurface::getTermIndex(6, 0, 4, 2)] = 3;
    a[PolynomialSurface::getTermIndex(6, 2, 0, 4)] = 3;
    a[PolynomialSurface::getTermIndex(6, 0, 2, 4)] = 3;
    a[PolynomialSurface::getTermIndex(6, 2, 2, 2)] = 6;
    a[PolynomialSurface::getTermIndex(6, 0, 0, 0)] = -1;
    RaySolidClassification classification;

    // Action
    const RaySolidQueryStatus status1 = solid.classifyRay(Ray(Vector3Dd(-3, 0.6, 0), Vector3Dd(1, 0, 0)),
        RayCrossingQuery(0, 10), classification);

    // Assert
    ASSERT_EQ(status1, RaySolidQueryStatus::Supported);
    ASSERT_EQ(classification.boundaries.size(), 2);
    EXPECT_NEAR(classification.boundaries.get(0).t, 2.2, 1e-8);
    EXPECT_NEAR(classification.boundaries.get(1).t, 3.8, 1e-8);

    // Action
    const RaySolidQueryStatus status2 = solid.classifyRay(Ray(Vector3Dd(-3, 0, 0), Vector3Dd(1, 0, 0)),
        RayCrossingQuery(java::Double::NEGATIVE_INFINITY, 10), classification);

    // Assert
    EXPECT_EQ(status2, RaySolidQueryStatus::Unsupported);
}
