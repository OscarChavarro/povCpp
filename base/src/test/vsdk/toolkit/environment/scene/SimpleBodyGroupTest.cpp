#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/AffinePlacement.h"
#include "vsdk/toolkit/environment/scene/AffinePlacementStatus.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleBodyGroup.h"

// C++ port of Java's SimpleBodyGroupTest (environment/scene).

static const double TOLERANCE = 1e-9;

static Ray
downwardRay(double x, double y)
{
    return Ray(Vector3Dd(x, y, 10), Vector3Dd(0, 0, -1));
}

// C++ helper: distance of the first hit of the group, or -1 without hit.
static double
hitDistance(SimpleBodyGroup& group, double x, double y)
{
    Ray* hit = group.doIntersectionFirstHit(downwardRay(x, y));
    double distance = hit != 0 ? hit->getT() : -1;

    delete hit;
    return distance;
}

static void
expectMinMax(const SimpleBodyGroup& group, const double* expected)
{
    double* minMax = group.getMinMax();

    for ( int i = 0; i < 6; i++ ) {
        EXPECT_NEAR(expected[i], minMax[i], TOLERANCE);
    }
    delete[] minMax;
}

TEST(SimpleBodyGroupTest, given_aNewGroup_when_read_then_isEmptyAndPlacedAtTheOrigin)
{
    // 1. Arrange
    SimpleBodyGroup group;

    // Action
    Vector3Dd corner = group.getTransformationMatrix().multiply(Vector3Dd(1, 2, 3));
    double* minMax = group.getMinMax();
    double distance = hitDistance(group, 0, 0);
    bool inverted = minMax[0] > minMax[3];
    delete[] minMax;

    // Assert
    EXPECT_EQ(0, group.getBodies().size());
    EXPECT_NEAR(0, corner.subtract(Vector3Dd(1, 2, 3)).length(), TOLERANCE);
    EXPECT_TRUE(inverted);
    EXPECT_EQ(-1, distance);
}

TEST(SimpleBodyGroupTest, given_bodiesPlacedInsideTheGroup_when_intersected_then_hitsThemWhereTheyAre)
{
    // 1. Arrange
    SimpleBody low;
    SimpleBody high;
    SimpleBodyGroup group;
    low.setGeometry(new Sphere(1));
    low.setPosition(Vector3Dd(5, 0, 0));
    high.setGeometry(new Sphere(1));
    high.setPosition(Vector3Dd(5, 0, 4));
    group.getBodies().add(&low);
    group.getBodies().add(&high);

    // Action
    double overTheBodies = hitDistance(group, 5, 0);
    double overTheOrigin = hitDistance(group, 0, 0);

    // Assert
    EXPECT_NEAR(5, overTheBodies, TOLERANCE);
    EXPECT_EQ(-1, overTheOrigin);
}

TEST(SimpleBodyGroupTest, given_aScaledRotatedAndMovedGroup_when_intersected_then_distanceIsInWorldUnits)
{
    // 1. Arrange
    Matrix4x4d quarterTurn = Matrix4x4d().axisRotation(java::Math::PI / 2, 0, 0, 1);
    SimpleBody body;
    SimpleBodyGroup group;
    body.setGeometry(new Sphere(1));
    body.setPosition(Vector3Dd(2, 0, 0));
    group.getBodies().add(&body);
    group.setScale(Vector3Dd(2, 2, 3));
    group.setRotation(quarterTurn);
    group.setRotationInverse(quarterTurn.inverse());
    group.setPosition(Vector3Dd(10, 0, 1));

    // Action
    // Center of the body in the world: (2, 0, 0) -> (4, 0, 0) -> (0, 4, 0) -> (10, 4, 1)
    double hit = hitDistance(group, 10, 4);
    double miss = hitDistance(group, 14, 0);

    // Assert
    EXPECT_NEAR(10 - (1 + 3), hit, TOLERANCE);
    EXPECT_EQ(-1, miss);
}

TEST(SimpleBodyGroupTest, given_aGroupScaleThatIsNotInvertible_when_intersected_then_returnsNull)
{
    // 1. Arrange
    SimpleBody body;
    SimpleBodyGroup flat;
    body.setGeometry(new Sphere(1));
    flat.getBodies().add(&body);

    for ( int axis = 0; axis < 3; axis++ ) {
        // Action
        flat.setScale(Vector3Dd(axis == 0 ? 0 : 1, axis == 1 ? 0 : 1, axis == 2 ? 0 : 1));
        double distance = hitDistance(flat, 0, 0);

        // Assert
        EXPECT_EQ(-1, distance);
    }
}

TEST(SimpleBodyGroupTest, given_placedBodies_when_boundsAreRequested_then_encloseThemInGroupCoordinates)
{
    // 1. Arrange
    const double expected[6] = {-6, -3, -1, 11, 3, 1};
    SimpleBody ball;
    SimpleBody brick;
    SimpleBody withoutGeometry;
    SimpleBodyGroup group;
    ball.setGeometry(new Sphere(1));
    ball.setPosition(Vector3Dd(-5, 0, 0));
    brick.setGeometry(new Box(2, 2, 2));
    brick.setPosition(Vector3Dd(10, 0, 0));
    brick.setScale(Vector3Dd(3, 1, 1));
    brick.setRotation(Matrix4x4d().axisRotation(java::Math::PI / 2, 0, 0, 1));

    // Action
    group.getBodies().add(&ball);
    group.getBodies().add(&brick);
    group.getBodies().add(&withoutGeometry);
    group.setPosition(Vector3Dd(100, 100, 100));

    // Assert
    expectMinMax(group, expected);
}

TEST(SimpleBodyGroupTest, given_aShearedBody_when_boundsAreRequested_then_usesItsAffinePlacement)
{
    // 1. Arrange
    const double expected[6] = {-2, -1, -1, 2, 1, 1};
    Matrix4x4d shear = Matrix4x4d::identityMatrix().withVal(0, 1, 1);
    Matrix4x4d shearInverse = Matrix4x4d::identityMatrix().withVal(0, 1, -1);
    SimpleBody body;
    SimpleBodyGroup group;
    body.setGeometry(new Box(2, 2, 2));

    // Action
    AffinePlacementStatus placed = body.setAffinePlacement(shear, shearInverse);
    group.getBodies().add(&body);

    // Assert
    EXPECT_EQ(AffinePlacementStatus::Valid, placed);
    expectMinMax(group, expected);
}
