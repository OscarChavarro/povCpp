#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Elements of a solid that are near each other without touching, and elements
that do touch: what the strict validation must tell apart ([MANT1988] Sec.
15.2, criterion 3).
C++ counterpart of Java's `PolyhedralBoundedSolidStrictContactsTest`.
*/
namespace {

typedef java::ArrayList<java::ArrayList<int> > FaceList;

void addFace(FaceList& faces, int count, const int* vertices)
{
    java::ArrayList<int> face;

    for ( int i = 0; i < count; i++ ) {
        face.add(vertices[i]);
    }
    faces.add(face);
}

bool isStrictlyValid(const java::ArrayList<Vector3Dd>& positions,
    const FaceList& faces)
{
    PolyhedralBoundedSolid* solid = PolyhedralBoundedSolidMeshConstructions
        ::createFromPolygonMesh(positions, faces);
    bool valid =
        PolyhedralBoundedSolidValidationEngine::validateStrict(solid);

    delete solid;
    return valid;
}

/**
Wedge of unit length whose thick end has the given height. Seen from above,
the two edges of that end are one on the other.
*/
bool isWedgeValid(double height)
{
    const int bottom[4] = { 0, 3, 2, 1 };
    const int top[4] = { 0, 4, 5, 3 };
    const int end[4] = { 1, 2, 5, 4 };
    const int left[3] = { 0, 1, 4 };
    const int right[3] = { 3, 5, 2 };
    java::ArrayList<Vector3Dd> positions;
    FaceList faces;

    positions.add(Vector3Dd(0, 0, 0));
    positions.add(Vector3Dd(1, 0, 0));
    positions.add(Vector3Dd(1, 1, 0));
    positions.add(Vector3Dd(0, 1, 0));
    positions.add(Vector3Dd(1, -0.2, height));
    positions.add(Vector3Dd(1, 1.2, height));
    addFace(faces, 4, bottom);
    addFace(faces, 4, top);
    addFace(faces, 4, end);
    addFace(faces, 3, left);
    addFace(faces, 3, right);
    return isStrictlyValid(positions, faces);
}

/** Prism over a square with a notch that ends near the opposite side. */
bool isNotchedPrismValid(double remaining)
{
    const int n = 7;
    const double profile[n][2] = { {0, 0}, {1, 0}, {1, 1}, {0.6, 1},
        {0.5, remaining}, {0.4, 1}, {0, 1} };
    java::ArrayList<Vector3Dd> positions;
    FaceList faces;
    int bottom[n];
    int top[n];

    for ( int i = 0; i < 2 * n; i++ ) {
        positions.add(Vector3Dd(profile[i % n][0], profile[i % n][1],
            i < n ? 0 : 1));
    }
    for ( int i = 0; i < n; i++ ) {
        const int side[4] = { i, (i + 1) % n, n + (i + 1) % n, n + i };
        addFace(faces, 4, side);
        bottom[i] = n - 1 - i;
        top[i] = n + i;
    }
    addFace(faces, n, bottom);
    addFace(faces, n, top);
    return isStrictlyValid(positions, faces);
}

}

TEST(PolyhedralBoundedSolidStrictContactsTest, WedgeOfASmallAngleItsSidesAreNotTakenForCoplanar) {
    // Action and Assert
    EXPECT_TRUE(isWedgeValid(0.5));
    EXPECT_TRUE(isWedgeValid(0.005));
}

TEST(PolyhedralBoundedSolidStrictContactsTest, NotchThatReachesTheOppositeSideIsRejected) {
    // Action and Assert
    EXPECT_TRUE(isNotchedPrismValid(0.2));
    EXPECT_TRUE(isNotchedPrismValid(1.0e-3));
    EXPECT_FALSE(isNotchedPrismValid(0.0));
    EXPECT_FALSE(isNotchedPrismValid(-0.1));
}
