#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "../element/RayCrossingTestCollector.h"

// Height fields as surfaces, as the VRML ElevationGrid.

namespace {

const double TOLERANCE = 1.0e-9;

java::ArrayList<double> values(const double* v, int n) {
    java::ArrayList<double> result;
    for ( int i = 0; i < n; i++ ) {
        result.add(v[i]);
    }
    return result;
}

// 3 x 3 points 1 apart; the first grid is the plane y = x + z
const double PLANE[9] = { 0, 1, 2, 1, 2, 3, 2, 3, 4 };
// A bump at the middle point
const double BUMP[9] = { 0, 0, 0, 0, 1, 0, 0, 0, 0 };

Ray downAt(double x, double z) {
    return Ray::fromAffine(Vector3Dd(x, 10, z), Vector3Dd(0, -1, 0));
}

}

TEST(ElevationGridSurfaceTest, HitsTheTrianglesOfEachCell) {
    // 1. Arrange
    ElevationGridSurface plane(3, 3, 1, 1, values(PLANE, 9));
    ElevationGridSurface bump(3, 3, 1, 1, values(BUMP, 9));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL | RayHit::DETAIL_UV, false);
    RayBoundary boundary;

    // Action
    const RayFirstHitStatus status = plane.queryFirstHit(downAt(1.25, 0.5), RayCrossingQuery(0, 100), &hit, &boundary);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status);
    EXPECT_NEAR(10 - 1.75, boundary.t, TOLERANCE);
    EXPECT_EQ(&plane, boundary.geometry);
    // Cell (1, 0), its first triangle (below the diagonal from (2, 0) to (1, 1))
    EXPECT_EQ(2, boundary.surfaceIndex);
    EXPECT_NEAR(0, hit.normal.subtract(Vector3Dd(-1, 1, -1).normalized()).length(), TOLERANCE);
    // Default texture coordinates: s along +X, t along +Z, 0 to 1
    EXPECT_NEAR(0.625, hit.u, TOLERANCE);
    EXPECT_NEAR(0.25, hit.v, TOLERANCE);
    EXPECT_EQ(8, plane.getPolygonCount());

    // The bump: on cell (0, 0) the second triangle holds the middle point
    EXPECT_NEAR(10 - 0.5, [&]() { RayHit h; bump.doIntersectionFirstHit(downAt(0.75, 0.75), &h); return h.getHitDistance(); }(), TOLERANCE);
    EXPECT_NEAR(10.0, [&]() { RayHit h; bump.doIntersectionFirstHit(downAt(0.25, 0.25), &h); return h.getHitDistance(); }(), TOLERANCE);
}

TEST(ElevationGridSurfaceTest, CcwAndNormalsPerCellOrientTheFront) {
    // 1. Arrange
    java::ArrayList<Vector3Dd> cellNormals;
    for ( int i = 0; i < 4; i++ ) {
        cellNormals.add(Vector3Dd(i, 1, 0));
    }
    ElevationGridSurface clockwise(3, 3, 1, 1, values(BUMP, 9), java::ArrayList<Vector3Dd>(), true,
        java::ArrayList<ColorRgb>(), true, java::ArrayList<Vector2Dd>(), false, true, 0);
    ElevationGridSurface perCell(3, 3, 1, 1, values(BUMP, 9), cellNormals, false,
        java::ArrayList<ColorRgb>(), true, java::ArrayList<Vector2Dd>(), true, true, 0);
    RayHit a(RayHit::DETAIL_NORMAL, false);
    RayHit b(RayHit::DETAIL_NORMAL, false);
    RayBoundary boundary;

    // Action
    clockwise.queryFirstHit(downAt(1.9, 1.9), RayCrossingQuery(0, 100), &a);
    perCell.queryFirstHit(downAt(1.9, 0.1), RayCrossingQuery(0, 100), &b, &boundary);
    RayHit detail(RayHit::DETAIL_NORMAL, false);
    const RayFirstHitStatus status = perCell.querySurfaceDetail(downAt(1.9, 0.1), boundary, &detail);

    // Assert
    EXPECT_LT(a.normal.y(), 0);
    EXPECT_NEAR(0, b.normal.subtract(Vector3Dd(1, 1, 0).normalized()).length(), TOLERANCE);
    ASSERT_EQ(RayFirstHitStatus::Hit, status);
    EXPECT_NEAR(0, detail.normal.subtract(Vector3Dd(1, 1, 0).normalized()).length(), TOLERANCE);
}

TEST(ElevationGridSurfaceTest, CrossingsAndBoundsAreThoseOfTheSurface) {
    // 1. Arrange
    ElevationGridSurface plane(3, 3, 1, 1, values(PLANE, 9));
    RayCrossingTestCollector crossings;
    GeometryBounds bounds;

    // Action
    plane.emitRayCrossings(downAt(0.5, 0.25), RayCrossingQuery(0, 100), crossings);
    plane.getBounds(bounds);

    // Assert
    ASSERT_EQ(1, crossings.roots.size());
    EXPECT_EQ(&plane, crossings.geometries.get(0));
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_NEAR(0, bounds.getMinimum().subtract(Vector3Dd(0, 0, 0)).length(), TOLERANCE);
    EXPECT_NEAR(0, bounds.getMaximum().subtract(Vector3Dd(2, 4, 2)).length(), TOLERANCE);
}

TEST(ElevationGridSurfaceTest, ExportsALaminaAndRejectsWrongSizes) {
    // 1. Arrange
    ElevationGridSurface bump(3, 3, 1, 1, values(BUMP, 9));
    ElevationGridSurface wrong(3, 2, 1, 1, values(BUMP, 9));
    GeometryBounds bounds;

    // Action
    PolyhedralBoundedSolid* solid = bump.exportToPolyhedralBoundedSolid();
    wrong.getBounds(bounds);

    // Assert
    ASSERT_NE(nullptr, solid);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
    EXPECT_EQ(16, PolyhedralBoundedSolidTopologySummary::from(solid).getFaceCount());
    EXPECT_EQ(1, PolyhedralBoundedSolidTopologySummary::from(solid).getShellCount());
    EXPECT_TRUE(bump.isValid());
    EXPECT_FALSE(wrong.isValid());
    EXPECT_EQ(0, wrong.getPolygonCount());
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, bounds.getKind());
    delete solid;
}
