#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/ReaderMitScene.h"

TEST(ReaderMitTriangles, CowImportsFacesMaterialsAndHasRealHits) {
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/cow.ray", &scene);
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(6, bodies.size());
    int total = 0;
    for (long int i = 0; i < bodies.size(); ++i) {
        TriangleMesh* mesh = dynamic_cast<TriangleMesh*>(bodies.get(i)->getGeometry());
        ASSERT_NE(nullptr, mesh);
        ASSERT_NE(nullptr, bodies.get(i)->getMaterial());
        EXPECT_GT(mesh->getNumTriangles(), 0);
        total += mesh->getNumTriangles();
    }
    EXPECT_EQ(3640, total);
    TriangleMesh* ground = dynamic_cast<TriangleMesh*>(bodies.get(0)->getGeometry());
    ASSERT_NE(nullptr, ground);
    EXPECT_EQ(2, ground->getNumTriangles());
    GeometryBounds bounds;
    ground->getBounds(bounds);
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_DOUBLE_EQ(-10, bounds.getMinimum().x());
    EXPECT_DOUBLE_EQ(-4, bounds.getMinimum().y());
    EXPECT_DOUBLE_EQ(10, bounds.getMaximum().z());
    RayHit groundHit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    ASSERT_TRUE(ground->doIntersectionFirstHit(
        Ray::fromAffine(Vector3Dd(0,0,0), Vector3Dd(0,-1,0)), &groundHit));
    EXPECT_DOUBLE_EQ(-4, groundHit.point.y());

    TriangleMesh* cow = dynamic_cast<TriangleMesh*>(bodies.get(1)->getGeometry());
    ASSERT_NE(nullptr, cow);
    java::ArrayList<int>& indices = cow->getTriangleIndexes();
    java::ArrayList<double>& positions = cow->getVertexPositions();
    bool found = false;
    for (int i = 0; i < cow->getNumTriangles() && !found; ++i) {
        const int a = indices.get(i*3), b = indices.get(i*3+1), c = indices.get(i*3+2);
        const Vector3Dd p(positions.get(a*3), positions.get(a*3+1), positions.get(a*3+2));
        const Vector3Dd q(positions.get(b*3), positions.get(b*3+1), positions.get(b*3+2));
        const Vector3Dd r(positions.get(c*3), positions.get(c*3+1), positions.get(c*3+2));
        const Vector3Dd cross = q.subtract(p).crossProduct(r.subtract(p));
        if (cross.dotProduct(cross) < 1e-8) continue;
        const Vector3Dd normal = cross.normalized();
        const Vector3Dd center = p.add(q).add(r).multiply(1.0/3.0);
        const Ray sample = Ray::fromAffine(center.add(normal), normal.multiply(-1));
        RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
        found = cow->doIntersectionFirstHit(sample, &hit);
        if (found) {
            RayHit typed(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
            RayBoundary boundary;
            EXPECT_EQ(RayFirstHitStatus::Hit,
                cow->queryFirstHit(sample, RayCrossingQuery(0,10), &typed, &boundary));
            EXPECT_EQ(cow, boundary.geometry);
            EXPECT_GE(boundary.surfaceIndex, 0);
        }
    }
    EXPECT_TRUE(found);
}

TEST(ReaderMitSolids, BoxAndHalfSpaceProduceActualSolidIntervals) {
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/box_offsets.ray", &scene);
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3,bodies.size());
    ASSERT_NE(nullptr,dynamic_cast<PlanarHalfSpace*>(bodies.get(0)->getGeometry()));
    ASSERT_NE(nullptr,dynamic_cast<Box*>(bodies.get(1)->getGeometry()));
    RaySolidClassification result;
    const Ray boxRay=Ray::fromAffine(Vector3Dd(-2,0,0.5),Vector3Dd(1,0,0));
    ASSERT_EQ(RaySolidQueryStatus::Supported,bodies.get(1)->classifyRay(boxRay,RayCrossingQuery(0,10),result));
    ASSERT_EQ(2,result.boundaries.size());
    EXPECT_NEAR(0.8,result.boundaries.get(0).t,1e-12); EXPECT_NEAR(2.1,result.boundaries.get(1).t,1e-12);
    const Ray groundRay=Ray::fromAffine(Vector3Dd(0,0,2),Vector3Dd(0,0,-1));
    ASSERT_EQ(RaySolidQueryStatus::Supported,bodies.get(0)->classifyRay(groundRay,RayCrossingQuery(0,10),result));
    ASSERT_EQ(1,result.boundaries.size()); ASSERT_EQ(2,result.insideSegments.size());
    EXPECT_DOUBLE_EQ(2,result.boundaries.get(0).t); EXPECT_FALSE(result.insideSegments.get(0)); EXPECT_TRUE(result.insideSegments.get(1));
}

#include <cmath>
#include <cstdio>
#include "java/lang/Exception.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
TEST(ReaderMitCsg, SculptureBlocksBuildCsgBodiesWithTheirEvaluator) {
    const char* files[2]={VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/csg_sculpture.ray",
        VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/csg_sculpture_pov.ray"};
    for (int i=0;i<2;++i) {
        SimpleScene scene;
        ReaderMitScene reader;
        reader.importEnvironment(files[i],&scene);
        java::ArrayList<SimpleBody*>& bodies=scene.getSimpleBodies();
        ASSERT_EQ(2,bodies.size());
        CsgBody* csg=dynamic_cast<CsgBody*>(bodies.get(1));
        ASSERT_NE(nullptr,csg);
        EXPECT_EQ(i==0 ? CsgBodyEvaluator::ROTH : CsgBodyEvaluator::CROSSING_MEMBERSHIP,csg->getEvaluator());
        EXPECT_EQ(3,csg->getNodeCount()); ASSERT_EQ(5,csg->getLeafCount());
        EXPECT_NE(csg->getLeaf(0)->getMaterial(),csg->getLeaf(2)->getMaterial());
        RayHit hit(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL,false);
        // Down the vertical hole: Roth sees no solid; the POV heuristic keeps the
        // nested union's internal surface of the x-axis cylinder.
        const bool axisHit=csg->doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(0,0,3),Vector3Dd(0,0,-1)),&hit);
        EXPECT_EQ(i==1,axisHit);
        if (axisHit) { EXPECT_NEAR(3-(0.8+std::sqrt(0.24)),hit.getHitDistance(),1e-12); }
        hit.reset(RayHit::DETAIL_POINT|RayHit::DETAIL_NORMAL);
        ASSERT_TRUE(csg->doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(0.6,0,3),Vector3Dd(0,0,-1)),&hit));
        EXPECT_NEAR(1.45,hit.getHitDistance(),1e-12);
        EXPECT_NEAR(1,hit.normal.z(),1e-12);
        EXPECT_EQ(csg->getLeaf(0)->getMaterial(),hit.material);
    }
}

TEST(ReaderMitCsg, MalformedBlocksAreRejected) {
    const char* bodies[4]={"csg union\nsphere 0 0 0 1\n",
        "csg xor\nsphere 0 0 0 1\nend\n",
        "csg union roth\ncsg intersection pov\nend\nend\n",
        "csg union\ntriangles\nend\nend\n"};
    const std::string path=testing::TempDir()+"reader_mit_csg_malformed.ray";
    for (int i=0;i<4;++i) {
        FILE* file=fopen(path.c_str(),"w");
        ASSERT_NE(nullptr,file);
        fputs(bodies[i],file); fclose(file);
        SimpleScene scene;
        ReaderMitScene reader;
        EXPECT_THROW(reader.importEnvironment(path.c_str(),&scene),java::Exception) << i;
    }
    std::remove(path.c_str());
}

TEST(ReaderMitPrimitives, PolySceneBuildsPlacedPolynomialBodies) {
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/poly_surfaces.ray", &scene);
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3, bodies.size());
    const PolynomialSurface* torus = dynamic_cast<const PolynomialSurface*>(bodies.get(1)->getGeometry());
    ASSERT_NE(nullptr, torus);
    EXPECT_EQ(4, torus->getOrder());
    EXPECT_TRUE(torus->usesSturmSequences());
    EXPECT_DOUBLE_EQ(-3.2, torus->getCoefficients()[PolynomialSurface::getTermIndex(4, 2, 0, 0)]);
    EXPECT_DOUBLE_EQ(-1.7, bodies.get(1)->getAffinePlacement().get(0, 3));
    // The tilted torus is hit on its outer equator from -x.
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    ASSERT_TRUE(bodies.get(1)->doIntersectionFirstHit(
        Ray::fromAffine(Vector3Dd(-6, 0, 0.5), Vector3Dd(1, 0, 0)), &hit));
    EXPECT_NEAR(6 - 1.7 - 1.6, hit.getHitDistance(), 1e-9);
    EXPECT_NEAR(-1, hit.normal.x(), 1e-9);
    CsgBody* saddle = dynamic_cast<CsgBody*>(bodies.get(2));
    ASSERT_NE(nullptr, saddle);
    ASSERT_EQ(2, saddle->getLeafCount());
    EXPECT_NE(nullptr, dynamic_cast<const PolynomialSurface*>(saddle->getLeaf(0)->getGeometry()));
    // Below the saddle (z < 0 on its x = 0 line) the cut sphere is solid.
    hit.reset(RayHit::DETAIL_POINT);
    ASSERT_TRUE(saddle->doIntersectionFirstHit(
        Ray::fromAffine(Vector3Dd(1.7, -5, -0.3), Vector3Dd(0, 1, 0)), &hit));
    EXPECT_NEAR(5 - std::sqrt(1.21 - 0.25), hit.getHitDistance(), 1e-9);
}

TEST(ReaderMitPrimitives, MalformedPolyAndTransformLinesAreRejected) {
    const char* bodies[7] = {"poly 8\nend\n", "poly 3\nterm 1 2 2 0\nend\n",
        "poly 2\nterm 1 2 0 0\n", "poly 2 fast\nend\n", "poly 2\nsphere 0 0 0 1\nend\n",
        "transform 1 0 0 0 0 1 0 0 0 0 0 0\nsphere 0 0 0 1\n", "transform 1 0 0 0 0 1 0 0 0 0 1 0\n"};
    const std::string path = testing::TempDir() + "reader_mit_poly_malformed.ray";
    for (int i = 0; i < 7; ++i) {
        FILE* file = fopen(path.c_str(), "w");
        ASSERT_NE(nullptr, file);
        fputs(bodies[i], file); fclose(file);
        SimpleScene scene;
        ReaderMitScene reader;
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), java::Exception) << i;
    }
    std::remove(path.c_str());
}
