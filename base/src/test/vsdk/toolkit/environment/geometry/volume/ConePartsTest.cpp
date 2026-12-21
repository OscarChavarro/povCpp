#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRayClassification.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.h"
#include "vsdk/toolkit/environment/scene/csg/CsgSegmentClassification.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgTree.h"
#include "../element/RayCrossingTestCollector.h"

// The parts of a cone (side, bottom disk, top disk) present independently,
// in the 8 combinations: hits, crossings, classification and B-rep.

namespace {

const double TOLERANCE = 1.0e-9;
const int SIDE = 1;
const int BOTTOM = 2;
const int TOP = 4;

Cone frustumWith(int parts) {
    // Radius 2 at z = 0, 1 at z = 2: the side is at radius 1.5 at z = 1
    return Cone(2, 1, 2, (parts & SIDE) != 0, (parts & BOTTOM) != 0, (parts & TOP) != 0);
}

// Down the axis direction, inside both disks
const Ray down = Ray::fromAffine(Vector3Dd(0.5, 0.25, 5), Vector3Dd(0, 0, -1));
// Across the side at z = 1, missing both disks
const Ray across = Ray::fromAffine(Vector3Dd(5, 0, 1), Vector3Dd(-1, 0, 0));

double firstHit(const Geometry& geometry, const Ray& ray) {
    RayHit hit;
    return geometry.doIntersectionFirstHit(ray, &hit) ? hit.getHitDistance() : -1.0;
}

// Volume with sign: positive when the faces look outwards
double brepVolume(PolyhedralBoundedSolid* solid) {
    double sum = 0;
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        for ( long j = 0; j < face->boundariesList.size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge* first = face->boundariesList.get(j)->boundaryStartHalfEdge;
            _PolyhedralBoundedSolidHalfEdge* he = first;
            do {
                const Vector3Dd a = he->startingVertex->position;
                const Vector3Dd b = he->next()->startingVertex->position;
                sum += first->startingVertex->position.dotProduct(a.crossProduct(b)) / 6.0;
                he = he->next();
            } while ( he != first );
        }
    }
    return sum;
}

}

TEST(ConePartsTest, OnlyTheClosedCombinationIsASolid) {
    for ( int parts = 0; parts < 8; parts++ ) {
        // 1. Arrange
        Cone cone = frustumWith(parts);

        // Action
        const bool closed = cone.isClosed();

        // Assert
        EXPECT_EQ(parts == (SIDE | BOTTOM | TOP), closed) << "parts " << parts;
        EXPECT_EQ((parts & SIDE) != 0, cone.hasSide());
        EXPECT_EQ((parts & BOTTOM) != 0, cone.hasBottom());
        EXPECT_EQ((parts & TOP) != 0, cone.hasTop());
    }
    // A disk of radius 0 is not needed to close the cone
    EXPECT_TRUE(Cone(1, 0, 2, true, true, false).isClosed());
    EXPECT_TRUE(Cone(0, 1, 2, true, false, true).isClosed());
    EXPECT_FALSE(Cone(1, 0, 2, true, false, true).isClosed());
}

TEST(ConePartsTest, RaysHitOnlyThePartsThatArePresent) {
    for ( int parts = 0; parts < 8; parts++ ) {
        // 1. Arrange
        Cone cone = frustumWith(parts);
        const double downExpected = (parts & TOP) ? 3.0 : (parts & BOTTOM) ? 5.0 : -1.0;
        const double acrossExpected = (parts & SIDE) ? 3.5 : -1.0;
        RayHit detail(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
        RayBoundary boundary;

        // Action
        const double downT = firstHit(cone, down);
        const double acrossT = firstHit(cone, across);
        const RayFirstHitStatus status = cone.queryFirstHit(across, RayCrossingQuery(0, 100), &detail, &boundary);
        // From just after the first side hit, the side is hit again at x = -1.5
        RayHit second;
        const RayFirstHitStatus secondStatus = cone.queryFirstHit(across, RayCrossingQuery(3.6, 100), &second);

        // Assert
        EXPECT_NEAR(downExpected, downT, TOLERANCE) << "parts " << parts;
        EXPECT_NEAR(acrossExpected, acrossT, TOLERANCE) << "parts " << parts;
        if ( parts & SIDE ) {
            ASSERT_EQ(RayFirstHitStatus::Hit, status);
            EXPECT_NEAR(3.5, boundary.t, TOLERANCE);
            EXPECT_NEAR(0, detail.point.subtract(Vector3Dd(1.5, 0, 1)).length(), TOLERANCE);
            // The side leans in by 1/2 per unit of height
            EXPECT_NEAR(0, detail.normal.subtract(Vector3Dd(2, 0, 1).normalized()).length(), TOLERANCE);
            ASSERT_EQ(RayFirstHitStatus::Hit, secondStatus);
            EXPECT_NEAR(6.5, second.getHitDistance(), TOLERANCE);
        }
        else {
            EXPECT_EQ(RayFirstHitStatus::Miss, status);
            EXPECT_EQ(RayFirstHitStatus::Miss, secondStatus);
        }
    }
}

TEST(ConePartsTest, CrossingsEnterAndLeaveOnlyTheClosedCone) {
    for ( int parts = 0; parts < 8; parts++ ) {
        // 1. Arrange
        Cone cone = frustumWith(parts);
        RayCrossingTestCollector acrossCrossings;
        RayCrossingTestCollector downCrossings;

        // Action
        const RayCrossingSupport support1 = cone.emitRayCrossings(across, RayCrossingQuery(0, 100), acrossCrossings);
        const RayCrossingSupport support2 = cone.emitRayCrossings(down, RayCrossingQuery(0, 100), downCrossings);

        // Assert
        ASSERT_EQ(RayCrossingSupport::Supported, support1);
        ASSERT_EQ(RayCrossingSupport::Supported, support2);
        const int disks = ((parts & BOTTOM) ? 1 : 0) + ((parts & TOP) ? 1 : 0);
        ASSERT_EQ((parts & SIDE) ? 2 : 0, acrossCrossings.roots.size()) << "parts " << parts;
        ASSERT_EQ(disks, downCrossings.roots.size()) << "parts " << parts;
        const bool closed = parts == (SIDE | BOTTOM | TOP);
        for ( long i = 0; i < acrossCrossings.roots.size(); i++ ) {
            EXPECT_NEAR(i == 0 ? 3.5 : 6.5, acrossCrossings.roots.get(i), TOLERANCE);
            const RayCrossingKind expected = !closed ? RayCrossingKind::Tangent :
                i == 0 ? RayCrossingKind::Entering : RayCrossingKind::Leaving;
            EXPECT_EQ(expected, acrossCrossings.kinds.get(i));
        }
        if ( disks == 2 ) {
            EXPECT_NEAR(3.0, downCrossings.roots.get(0), TOLERANCE);
            EXPECT_NEAR(5.0, downCrossings.roots.get(1), TOLERANCE);
        }
    }
}

TEST(ConePartsTest, RothClassificationOnlyForTheClosedCone) {
    for ( int parts = 0; parts < 8; parts++ ) {
        // 1. Arrange
        Cone cone = frustumWith(parts);
        RaySolidClassification result;

        // Action
        const RaySolidQueryStatus status = cone.classifyRay(across, RayCrossingQuery(0, 100), result);
        const GeometryContainment center = cone.classifyPoint(Vector3Dd(0, 0, 1), 1e-6);
        const int legacyCenter = cone.doContainmentTest(Vector3Dd(0, 0, 1), 1e-6);
        const int legacyOnBottom = cone.doContainmentTest(Vector3Dd(0.5, 0, 0), 1e-6);
        const int legacyOnSide = cone.doContainmentTest(Vector3Dd(0, 1.5, 1), 1e-6);

        // Assert
        if ( parts == (SIDE | BOTTOM | TOP) ) {
            ASSERT_EQ(RaySolidQueryStatus::Supported, status);
            ASSERT_EQ(2, result.boundaries.size());
            ASSERT_EQ(3, result.insideSegments.size());
            EXPECT_NEAR(3.5, result.boundaries.get(0).t, TOLERANCE);
            EXPECT_NEAR(6.5, result.boundaries.get(1).t, TOLERANCE);
            EXPECT_FALSE(result.insideSegments.get(0));
            EXPECT_TRUE(result.insideSegments.get(1));
            EXPECT_FALSE(result.insideSegments.get(2));
            EXPECT_EQ(GeometryContainment::Inside, center);
            EXPECT_EQ(Geometry::INSIDE, legacyCenter);
        }
        else {
            EXPECT_EQ(RaySolidQueryStatus::Unsupported, status) << "parts " << parts;
            EXPECT_EQ(0, result.boundaries.size());
            EXPECT_EQ(GeometryContainment::Unsupported, center);
            // An open cone has no interior, only its surface
            EXPECT_EQ(Geometry::OUTSIDE, legacyCenter);
            EXPECT_EQ((parts & BOTTOM) ? Geometry::LIMIT : Geometry::OUTSIDE, legacyOnBottom);
            EXPECT_EQ((parts & SIDE) ? Geometry::LIMIT : Geometry::OUTSIDE, legacyOnSide);
        }
    }
}

TEST(ConePartsTest, ClassifiesRaysThroughTangentToAndMissingTheClosedCone) {
    // 1. Arrange
    Cone cone(1, 0, 2);
    // Down the axis from above the apex; along the side line x = 1 - z/2 from outside; far away
    const Ray axis = Ray::fromAffine(Vector3Dd(0, 0, 3), Vector3Dd(0, 0, -1));
    const Ray grazing = Ray::fromAffine(Vector3Dd(1, -3, 0), Vector3Dd(0, 1, 0));
    const Ray miss = Ray::fromAffine(Vector3Dd(5, 5, 1), Vector3Dd(0, 1, 0));
    RaySolidClassification a, g, m;

    // Action
    const RaySolidQueryStatus s1 = cone.classifyRay(axis, RayCrossingQuery(0, 10), a);
    const RaySolidQueryStatus s2 = cone.classifyRay(grazing, RayCrossingQuery(0, 10), g);
    const RaySolidQueryStatus s3 = cone.classifyRay(miss, RayCrossingQuery(0, 10), m);
    // Starting inside the cone, below the apex
    RaySolidClassification inside;
    const RaySolidQueryStatus s4 = cone.classifyRay(axis, RayCrossingQuery(2, 10), inside);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, s1);
    ASSERT_EQ(2, a.boundaries.size());
    EXPECT_NEAR(1.0, a.boundaries.get(0).t, TOLERANCE);
    EXPECT_NEAR(3.0, a.boundaries.get(1).t, TOLERANCE);
    // A line touching the rim encloses no interior
    ASSERT_EQ(RaySolidQueryStatus::Supported, s2);
    EXPECT_EQ(0, g.boundaries.size());
    EXPECT_FALSE(g.insideSegments.get(0));
    ASSERT_EQ(RaySolidQueryStatus::Supported, s3);
    EXPECT_EQ(0, m.boundaries.size());
    ASSERT_EQ(RaySolidQueryStatus::Supported, s4);
    EXPECT_TRUE(inside.insideSegments.get(0));
    ASSERT_EQ(1, inside.boundaries.size());
    EXPECT_NEAR(3.0, inside.boundaries.get(0).t, TOLERANCE);
}

TEST(ConePartsTest, TheClosedConeTakesPartInCsgWithABox) {
    // 1. Arrange
    // A cylinder of radius 1 from z = 0 to 2 and a box from x = 0 to 2 around it
    SimpleBody cylinder, box;
    cylinder.setGeometry(new Cone(1, 1, 2));
    box.setGeometry(new Box(Vector3Dd(0, -1, 0), Vector3Dd(2, 1, 2)));
    CsgBodyOperand c(cylinder), b(box);
    CsgTree unionTree(CsgOperation::UNION), difference(CsgOperation::DIFFERENCE);
    ASSERT_TRUE(unionTree.addOperand(c)); ASSERT_TRUE(unionTree.addOperand(b));
    ASSERT_TRUE(difference.addOperand(c)); ASSERT_TRUE(difference.addOperand(b));
    const Ray alongX = Ray::fromAffine(Vector3Dd(-3, 0, 1), Vector3Dd(1, 0, 0));
    CsgRayClassification u, d;

    // Action
    const RaySolidQueryStatus s1 = CsgRothRayClassifier::classify(unionTree, alongX, RayCrossingQuery(0, 20), u);
    const RaySolidQueryStatus s2 = CsgRothRayClassifier::classify(difference, alongX, RayCrossingQuery(0, 20), d);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, s1);
    ASSERT_EQ(2, u.getSolid().boundaries.size());
    EXPECT_NEAR(2.0, u.getSolid().boundaries.get(0).t, TOLERANCE);
    EXPECT_NEAR(5.0, u.getSolid().boundaries.get(1).t, TOLERANCE);
    ASSERT_EQ(RaySolidQueryStatus::Supported, s2);
    ASSERT_EQ(2, d.getSolid().boundaries.size());
    EXPECT_NEAR(2.0, d.getSolid().boundaries.get(0).t, TOLERANCE);
    EXPECT_NEAR(3.0, d.getSolid().boundaries.get(1).t, TOLERANCE);

    // An open cylinder cannot take part
    SimpleBody open;
    open.setGeometry(new Cone(1, 1, 2, true, false, true));
    CsgBodyOperand o(open);
    CsgTree openUnion(CsgOperation::UNION);
    ASSERT_TRUE(openUnion.addOperand(o)); ASSERT_TRUE(openUnion.addOperand(b));
    CsgRayClassification ou;
    EXPECT_EQ(RaySolidQueryStatus::Unsupported,
        CsgRothRayClassifier::classify(openUnion, alongX, RayCrossingQuery(0, 20), ou));
}

TEST(ConePartsTest, ExportsAValidBrepForEveryCombination) {
    // Shells, faces and vertices with n sides; -1: the closed solid, not counted
    const int n = 24;
    const int expected[8][3] = {
        { 0, 0, 0 },                    // nothing
        { 1, -1, -1 },                  // side: the lamina of genus 1
        { 1, 2, n },                    // bottom disk
        { 1, 2 * n + 2, 3 * n },        // side and bottom: a cup
        { 1, 2, n },                    // top disk
        { 1, 2 * n + 2, 3 * n },        // side and top: a cup
        { 2, 4, 2 * n },                // both disks
        { 1, -1, -1 }                   // closed
    };
    for ( int parts = 0; parts < 8; parts++ ) {
        // 1. Arrange
        Cone cone = frustumWith(parts);

        // Action
        PolyhedralBoundedSolid* solid = cone.exportToPolyhedralBoundedSolid(n, 1);
        PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary::from(solid);

        // Assert
        if ( parts != 0 ) {
            EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false)) << "parts " << parts;
        }
        EXPECT_EQ(expected[parts][0], summary.getShellCount()) << "parts " << parts;
        if ( expected[parts][1] >= 0 ) {
            EXPECT_EQ(expected[parts][1], summary.getFaceCount()) << "parts " << parts;
            EXPECT_EQ(expected[parts][2], summary.getVertexCount()) << "parts " << parts;
        }
        // Only the closed cone encloses a volume: the frustum's is 14 pi / 3
        const double volume = parts == 7 ? 14.0 * M_PI / 3.0 : 0.0;
        EXPECT_NEAR(volume, brepVolume(solid), 0.02 * 14.0 * M_PI / 3.0) << "parts " << parts;
        // The B-rep is hit where the cone is, within the chord of its polygons
        if ( parts != 0 ) {
            EXPECT_NEAR(firstHit(cone, down), firstHit(*solid, down), 0.02) << "parts " << parts;
            EXPECT_NEAR(firstHit(cone, across), firstHit(*solid, across), 0.02) << "parts " << parts;
        }
        delete solid;
    }
}

TEST(ConePartsTest, ExportsTheCupsOfACylinderAndTheDiskOfAConeWithApex) {
    // 1. Arrange
    Cone cup(1.5, 1.5, 3, true, true, false);
    Cone apexUp(1, 0, 2, false, true, true);

    // Action
    PolyhedralBoundedSolid* cupSolid = cup.exportToPolyhedralBoundedSolid(12, 1);
    PolyhedralBoundedSolid* disk = apexUp.exportToPolyhedralBoundedSolid(12, 1);
    // withCaps false keeps only the side
    PolyhedralBoundedSolid* none = apexUp.exportToPolyhedralBoundedSolid(12, 1, false);

    // Assert
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(cupSolid, false));
    EXPECT_EQ(26, cupSolid->getPolygonsList().size());
    EXPECT_NEAR(0.0, brepVolume(cupSolid), 1e-9);
    // The top disk of radius 0 does not exist
    EXPECT_EQ(2, disk->getPolygonsList().size());
    EXPECT_EQ(0, none->getPolygonsList().size());
    delete cupSolid;
    delete disk;
    delete none;
}
