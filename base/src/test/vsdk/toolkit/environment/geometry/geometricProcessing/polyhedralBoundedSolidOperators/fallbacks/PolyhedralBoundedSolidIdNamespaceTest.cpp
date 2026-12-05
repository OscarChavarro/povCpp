#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
Identifiers of the faces and vertices made during a set operation
([MANT1988] 15.4).
C++ counterpart of Java's `PolyhedralBoundedSolidIdNamespaceTest`.
*/
namespace {

typedef _PolyhedralBoundedSolidIdNamespace IdNamespace;
typedef PolyhedralBoundedSolidTestFixtures Fixtures;

}

TEST(PolyhedralBoundedSolidIdNamespaceTest, TwoSolidsWithTheSameIdsUpdatedTheOnesOfTheFirstAreMoved) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> pair =
        Fixtures::createDisjointBoxPair();
    PolyhedralBoundedSolid* reference = pair.get(0);
    PolyhedralBoundedSolid* updated = pair.get(1);
    int maxVertex = reference->getMaxVertexId();
    int maxFace = reference->getMaxFaceId();

    // Action
    IdNamespace::updmaxnames(updated, reference);

    // Assert
    for ( long i = 0; i < updated->getVerticesList().size(); i++ ) {
        int id = updated->getVerticesList().get(i)->id;
        EXPECT_GT(id, maxVertex);
        EXPECT_LE(id, updated->getMaxVertexId());
    }
    for ( long i = 0; i < updated->getPolygonsList().size(); i++ ) {
        int id = updated->getPolygonsList().get(i)->id;
        EXPECT_GT(id, maxFace);
        EXPECT_LE(id, updated->getMaxFaceId());
    }
    delete reference;
    delete updated;
}

TEST(PolyhedralBoundedSolidIdNamespaceTest, IdsTakenAreNewAndBothSolidsKnowThem) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> pair =
        Fixtures::createDisjointBoxPair();
    PolyhedralBoundedSolid* a = pair.get(0);
    PolyhedralBoundedSolid* b = pair.get(1);
    IdNamespace::updmaxnames(b, a);
    int maxVertex = b->getMaxVertexId();
    int maxFace = b->getMaxFaceId();
    IdNamespace ids(a, b);

    // Action
    int announcedVertex = ids.peekNextVertexId();
    int announcedFace = ids.peekNextFaceId();
    int firstVertex = ids.nextVertexId(a, b);
    int secondVertex = IdNamespace::nextVertexId(a, b, &ids);
    int firstFace = ids.nextFaceId(a, b);
    int faceOfOneSolid = ids.nextFaceId(a);

    // Assert
    EXPECT_EQ(maxVertex + 1, announcedVertex);
    EXPECT_EQ(maxFace + 1, announcedFace);
    EXPECT_EQ(maxVertex + 1, firstVertex);
    EXPECT_EQ(maxVertex + 2, secondVertex);
    EXPECT_EQ(maxFace + 1, firstFace);
    EXPECT_EQ(maxFace + 2, faceOfOneSolid);
    EXPECT_EQ(maxVertex + 2, a->getMaxVertexId());
    EXPECT_EQ(maxVertex + 2, b->getMaxVertexId());
    EXPECT_EQ(maxFace + 2, a->getMaxFaceId());
    EXPECT_EQ(maxFace + 1, b->getMaxFaceId());
    delete a;
    delete b;
}

TEST(PolyhedralBoundedSolidIdNamespaceTest, NoNamespaceFollowsTheGreatestOfBothSolids) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> pair =
        Fixtures::createDisjointBoxPair();
    PolyhedralBoundedSolid* a = pair.get(0);
    PolyhedralBoundedSolid* b = pair.get(1);
    a->setMaxVertexId(50);
    b->setMaxVertexId(70);

    // Action
    int greaterInSecond = IdNamespace::nextVertexId(a, b, nullptr);
    int greaterInFirst = IdNamespace::nextVertexId(b, a, nullptr);

    // Assert
    EXPECT_EQ(71, greaterInSecond);
    EXPECT_EQ(71, greaterInFirst);
    delete a;
    delete b;
}
