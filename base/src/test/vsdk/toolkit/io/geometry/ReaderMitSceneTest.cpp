#include <cmath>
#include <cstdio>
#include <string>
#include <gtest/gtest.h>
#include "java/lang/Exception.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"

TEST(ReaderMitSceneTest, HeightfieldSceneReadsAltimetryRelativeToTheScene) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/heightfield_terrain.ray", &scene);
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(2, bodies.size());
    // Straight down onto the grid centre (local 32, 32) lands on its height.
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);

    // Action
    const HeightFieldSolid* terrain = dynamic_cast<const HeightFieldSolid*>(bodies.get(0)->getGeometry());

    // Assert
    ASSERT_NE(nullptr, terrain);
    EXPECT_EQ(65, terrain->getColumnCount());
    EXPECT_DOUBLE_EQ(0.6, terrain->getMinimum().y());

    // Action
    const bool intersects = bodies.get(0)->doIntersectionFirstHit(
        Ray::fromAffine(Vector3Dd(0, 0, 10), Vector3Dd(0, 0, -1)), &hit);

    // Assert
    ASSERT_TRUE(intersects);
    EXPECT_NEAR(10 - 0.15*terrain->getHeight(32, 32), hit.getHitDistance(), 1e-9);
    EXPECT_GT(hit.normal.z(), 0);
}

TEST(ReaderMitSceneTest, MalformedHeightfieldLinesAreRejected) {
    // 1. Arrange
    const std::string altimetry = testing::TempDir() + "reader_mit_hf.alt";
    FILE* file = fopen(altimetry.c_str(), "w");
    ASSERT_NE(nullptr, file);
    fputs("altimetry 2 2\n0 1\n1 2\n", file); fclose(file);
    const std::string camera = "eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n";
    const std::string bodies[4] = {"heightfield\n", "heightfield missing.alt\n",
        "heightfield reader_mit_hf.alt water 3\n", "heightfield reader_mit_hf.alt level 1\n"};
    const std::string path = testing::TempDir() + "reader_mit_hf.ray";
    SimpleScene validScene;
    ReaderMitScene validReader;

    // Action / Assert
    for (int i = 0; i < 4; ++i) {
        file = fopen(path.c_str(), "w");
        ASSERT_NE(nullptr, file);
        fputs((camera + bodies[i]).c_str(), file); fclose(file);
        SimpleScene scene;
        ReaderMitScene reader;
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), java::Exception) << i;
    }

    // Action
    file = fopen(path.c_str(), "w");
    fputs((camera + "heightfield reader_mit_hf.alt water 0.5\n").c_str(), file); fclose(file);
    validReader.importEnvironment(path.c_str(), &validScene);
    std::remove(path.c_str());
    std::remove(altimetry.c_str());

    // Assert
    ASSERT_EQ(1, validScene.getSimpleBodies().size());
}

TEST(ReaderMitSceneTest, ClassicPrimitivesRotationAndCubemapAreRead) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;

#ifndef VITRAL_WITH_JPEG
    // Action / Assert
    // Without a JPEG decoder the cubemap faces cannot be read.
    EXPECT_THROW(reader.importEnvironment(
        VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/object.ray", &scene), java::Exception);
    GTEST_SKIP() << "built without JPEG support";
#endif

    // Action
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/object.ray", &scene);
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

    // Assert
    ASSERT_EQ(12, bodies.size());
    const Box* cube = dynamic_cast<const Box*>(bodies.get(1)->getGeometry());
    ASSERT_NE(nullptr, cube);
    EXPECT_DOUBLE_EQ(1.0, cube->getSize().x());
    EXPECT_DOUBLE_EQ(-2.0, bodies.get(1)->getPosition().x());
    EXPECT_NE(nullptr, dynamic_cast<const Cone*>(bodies.get(2)->getGeometry()));
    // `rotation 0 0.3 0` turns every later primitive about its own origin.
    EXPECT_GT(std::fabs(bodies.get(1)->getRotation().get(0, 2)) + std::fabs(bodies.get(1)->getRotation().get(2, 0)), 0.1);
    EXPECT_NE(nullptr, dynamic_cast<CubemapBackground*>(scene.getActiveBackground()));
    // The six cubemap faces are scene resources.
    EXPECT_EQ(6, scene.getImages().size());
}

TEST(ReaderMitSceneTest, MeshPolyhedralAndTorusBodiesHaveRealHits) {
    // 1. Arrange
    const char* scenes[3] = {"quadmesh_test.ray", "balls_featured_object.ray", "balls_torus.ray"};

    // Action / Assert
    for (int i = 0; i < 3; ++i) {
        SimpleScene scene;
        ReaderMitScene reader;
        const std::string path = std::string(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/") + scenes[i];
        reader.importEnvironment(path.c_str(), &scene);
        java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
        ASSERT_LE(2, bodies.size()) << scenes[i];
        SimpleBody* center = bodies.get(1);
        if (i == 0) { EXPECT_NE(nullptr, dynamic_cast<const QuadMesh*>(center->getGeometry())); }
        if (i == 1) { EXPECT_NE(nullptr, dynamic_cast<const PolyhedralBoundedSolid*>(center->getGeometry())); }
        if (i == 2) { EXPECT_NE(nullptr, dynamic_cast<const Torus*>(center->getGeometry())); }
        // Every object sits at the origin and is hit from above.
        const double height = i == 2 ? 0.13 : 0.0;
        RayHit hit(RayHit::DETAIL_POINT, false);
        const Vector3Dd origin = i == 2 ? Vector3Dd(0.36, 0, 5) : Vector3Dd(0, 0, 5);
        ASSERT_TRUE(center->doIntersectionFirstHit(Ray(origin, Vector3Dd(0, 0, -1)), &hit)) << scenes[i];
        EXPECT_LT(hit.getHitDistance(), 5.0) << scenes[i];
        if (i == 2) { EXPECT_NEAR(5 - height, hit.getHitDistance(), 1e-6); }
    }
}

TEST(ReaderMitSceneTest, TexturesAndBumpMapsAreSharedSceneResources) {
    // 1. Arrange
    const std::string path = testing::TempDir() + "reader_mit_textures.ray";
    FILE* file = fopen(path.c_str(), "w");
    ASSERT_NE(nullptr, file);
    fputs("eye 0 -5 0\nup 0 0 1\nlookat 0 0 0\n"
          "texture \"" VITRAL_REPOSITORY_ROOT "/etc/textures/miniearth.png\"\n"
          "bumpmap \"" VITRAL_REPOSITORY_ROOT "/etc/bumpmaps/earth.bw\" 1 1 0.2\n"
          "sphere -2 0 0 1\nsphere 2 0 0 1\n"
          "texture \"" VITRAL_REPOSITORY_ROOT "/etc/textures/miniearth.png\"\n"
          "notexture\nnobumpmap\nsphere 0 0 2 1\n", file);
    fclose(file);
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(path.c_str(), &scene);
    std::remove(path.c_str());

    // Action
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

    // Assert
    ASSERT_EQ(3, bodies.size());
    ASSERT_NE(nullptr, bodies.get(0)->getTexture());
    ASSERT_NE(nullptr, bodies.get(0)->getNormalMap());
    EXPECT_EQ(bodies.get(0)->getTexture(), bodies.get(1)->getTexture());
    EXPECT_EQ(bodies.get(0)->getNormalMap(), bodies.get(1)->getNormalMap());
    EXPECT_EQ(nullptr, bodies.get(2)->getTexture());
    EXPECT_EQ(nullptr, bodies.get(2)->getNormalMap());
    // A repeated texture file is loaded once.
    EXPECT_EQ(1, scene.getImages().size());
    EXPECT_EQ(1, scene.getNormalMaps().size());
    // Removing a body leaves the shared resources to the scene.
    delete bodies.get(0);

    // Action
    bodies.remove((long int)0);

    // Assert
    EXPECT_EQ(scene.getImages().get(0), bodies.get(0)->getTexture());
}

TEST(ReaderMitSceneTest, ResourcesResolveFromTheSceneDirectory) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;

    // Action
    // bumpMapping.ray names its files relative to its own directory.
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/bumpMapping.ray", &scene);

    // Assert
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    EXPECT_NE(nullptr, scene.getSimpleBodies().get(0)->getTexture());
    EXPECT_NE(nullptr, scene.getSimpleBodies().get(0)->getNormalMap());
}

TEST(ReaderMitSceneTest, UnknownAndMalformedCommandsAreRejected) {
    // 1. Arrange
    const char* bodies[10] = {"spheer 0 0 0 1\n", "cube 0 0 0 -1\n", "texture /nonexistent/file.png\n",
        "quads\nv 0 0 0\nq 0 1 2 3\nend\n", "rotation 1 2\n", "v 0 0 0\n",
        "light 1 1 1 spot 0 0 0\n", "appel 4 0 0 0\n", "quads\nv 0 0 0\n", "csg union\ntorus 0 0 0 1 0.2\nend\n"};
    const std::string path = testing::TempDir() + "reader_mit_commands_malformed.ray";

    // Action / Assert
    for (int i = 0; i < 10; ++i) {
        FILE* file = fopen(path.c_str(), "w");
        ASSERT_NE(nullptr, file);
        fputs("eye 0 -5 0\nup 0 0 1\nlookat 0 0 0\n", file);
        fputs(bodies[i], file);
        fclose(file);
        SimpleScene scene;
        ReaderMitScene reader;
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), java::Exception) << i;
    }

    std::remove(path.c_str());
}

TEST(ReaderMitSceneTest, PrismsAreParametricBodiesAndCsgOperands) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/prism_csg.ray", &scene);
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(4, bodies.size());
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);

    // Action
    const Prism* star = dynamic_cast<const Prism*>(bodies.get(1)->getGeometry());

    // Assert
    ASSERT_NE(nullptr, star);
    EXPECT_EQ(10, star->getNumberOfSides());
    EXPECT_DOUBLE_EQ(0.6, star->getHeight());
    EXPECT_DOUBLE_EQ(-2.3, bodies.get(1)->getPosition().x());
    EXPECT_NE(nullptr, dynamic_cast<CsgBody*>(bodies.get(2)));
    EXPECT_NE(nullptr, dynamic_cast<CsgBody*>(bodies.get(3)));

    // Action
    // The star prism is hit on its top cap; its notch between two points is not
    const bool intersects1 =
        bodies.get(1)->doIntersectionFirstHit(Ray(Vector3Dd(-2.3, 0, 5), Vector3Dd(0, 0, -1)), &hit);

    // Assert
    ASSERT_TRUE(intersects1);
    EXPECT_NEAR(5 - 0.6, hit.getHitDistance(), 1e-9);

    // Action
    const bool intersects2 =
        bodies.get(1)->doIntersectionFirstHit(Ray(Vector3Dd(-2.3 - 0.411449, 0.566312, 5), Vector3Dd(0, 0, -1)), &hit);

    // Assert
    EXPECT_FALSE(intersects2);

    // Action
    // The spherical bite of the difference: the ray down the axis reaches the
    // bottom of the bite, at z = 1.4 - 0.75
    const bool intersects3 =
        bodies.get(2)->doIntersectionFirstHit(Ray(Vector3Dd(0, 0, 5), Vector3Dd(0, 0, -1)), &hit);

    // Assert
    ASSERT_TRUE(intersects3);
    EXPECT_NEAR(5 - 0.65, hit.getHitDistance(), 1e-9);
}

TEST(ReaderMitSceneTest, MalformedPrismsAreRejected) {
    // 1. Arrange
    const char* lines[5] = {"prism 0 0 0 1 2 0 0 1 0\n", "prism 0 0 0 -1 3 0 0 1 0 0 1\n",
        "prism 0 0 0 1 3 0 0 1 0\n", "prism 0 0 0 1 4 0 0 1 1 1 0 0 1\n",
        "prism 0 0 0 1 3 0 0 1 0 0 1 7\n"};
    const std::string path = testing::TempDir() + "reader_mit_prism_malformed.ray";

    // Action / Assert
    for (int i = 0; i < 5; ++i) {
        FILE* file = fopen(path.c_str(), "w");
        ASSERT_NE(nullptr, file);
        fputs("eye 0 -5 0\nup 0 0 1\nlookat 0 0 0\n", file);
        fputs(lines[i], file);
        fclose(file);
        SimpleScene scene;
        ReaderMitScene reader;
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), java::Exception) << i;
    }

    std::remove(path.c_str());
}

TEST(ReaderMitSceneTest, CowImportsFacesMaterialsAndHasRealHits) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/cow.ray", &scene);
    int total = 0;
    GeometryBounds bounds;
    RayHit groundHit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    bool found = false;

    // Action
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

    // Assert
    ASSERT_EQ(6, bodies.size());
    for (long int i = 0; i < bodies.size(); ++i) {
        TriangleMesh* mesh = dynamic_cast<TriangleMesh*>(bodies.get(i)->getGeometry());
        ASSERT_NE(nullptr, mesh);
        ASSERT_NE(nullptr, bodies.get(i)->getMaterial());
        EXPECT_GT(mesh->getNumTriangles(), 0);
        total += mesh->getNumTriangles();
    }
    EXPECT_EQ(3640, total);

    // Action
    TriangleMesh* ground = dynamic_cast<TriangleMesh*>(bodies.get(0)->getGeometry());
    TriangleMesh* cow = dynamic_cast<TriangleMesh*>(bodies.get(1)->getGeometry());

    // Assert
    ASSERT_NE(nullptr, ground);
    ASSERT_NE(nullptr, cow);
    EXPECT_EQ(2, ground->getNumTriangles());

    // Action
    ground->getBounds(bounds);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_DOUBLE_EQ(-10, bounds.getMinimum().x());
    EXPECT_DOUBLE_EQ(-4, bounds.getMinimum().y());
    EXPECT_DOUBLE_EQ(10, bounds.getMaximum().z());

    // Action
    const bool intersects = ground->doIntersectionFirstHit(
        Ray::fromAffine(Vector3Dd(0,0,0), Vector3Dd(0,-1,0)), &groundHit);

    // Assert
    ASSERT_TRUE(intersects);
    EXPECT_DOUBLE_EQ(-4, groundHit.point.y());

    // Action / Assert
    java::ArrayList<int>& indices = cow->getTriangleIndexes();
    java::ArrayList<double>& positions = cow->getVertexPositions();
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

    // Assert
    EXPECT_TRUE(found);
}

TEST(ReaderMitSceneTest, BoxAndHalfSpaceProduceActualSolidIntervals) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/box_offsets.ray", &scene);
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3,bodies.size());
    ASSERT_NE(nullptr,dynamic_cast<PlanarHalfSpace*>(bodies.get(0)->getGeometry()));
    ASSERT_NE(nullptr,dynamic_cast<Box*>(bodies.get(1)->getGeometry()));
    RaySolidClassification result;
    const Ray boxRay=Ray::fromAffine(Vector3Dd(-2,0,0.5),Vector3Dd(1,0,0));
    const Ray groundRay=Ray::fromAffine(Vector3Dd(0,0,2),Vector3Dd(0,0,-1));

    // Action
    const RaySolidQueryStatus status1 =
        bodies.get(1)->classifyRay(boxRay,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,status1);
    ASSERT_EQ(2,result.boundaries.size());
    EXPECT_NEAR(0.8,result.boundaries.get(0).t,1e-12);
    EXPECT_NEAR(2.1,result.boundaries.get(1).t,1e-12);

    // Action
    const RaySolidQueryStatus status2 =
        bodies.get(0)->classifyRay(groundRay,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,status2);
    ASSERT_EQ(1,result.boundaries.size()); ASSERT_EQ(2,result.insideSegments.size());
    EXPECT_DOUBLE_EQ(2,result.boundaries.get(0).t); EXPECT_FALSE(result.insideSegments.get(0));
    EXPECT_TRUE(result.insideSegments.get(1));
}

TEST(ReaderMitSceneTest, SculptureBlocksBuildCsgBodiesWithTheirEvaluator) {
    // 1. Arrange
    const char* files[2]={VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/csg_sculpture.ray",
        VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/csg_sculpture_pov.ray"};

    // Action / Assert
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

TEST(ReaderMitSceneTest, MalformedBlocksAreRejected) {
    // 1. Arrange
    const char* bodies[4]={"csg union\nsphere 0 0 0 1\n",
        "csg xor\nsphere 0 0 0 1\nend\n",
        "csg union roth\ncsg intersection pov\nend\nend\n",
        "csg union\ntriangles\nend\nend\n"};
    const std::string path=testing::TempDir()+"reader_mit_csg_malformed.ray";

    // Action / Assert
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

TEST(ReaderMitSceneTest, PolySceneBuildsPlacedPolynomialBodies) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/poly_surfaces.ray", &scene);
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3, bodies.size());
    // The tilted torus is hit on its outer equator from -x.
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);

    // Action
    const PolynomialSurface* torus = dynamic_cast<const PolynomialSurface*>(bodies.get(1)->getGeometry());

    // Assert
    ASSERT_NE(nullptr, torus);
    EXPECT_EQ(4, torus->getOrder());

    // Action
    CsgBody* saddle = dynamic_cast<CsgBody*>(bodies.get(2));
    const bool sturmSequencesUsed = torus->usesSturmSequences();

    // Assert
    EXPECT_TRUE(sturmSequencesUsed);
    EXPECT_DOUBLE_EQ(-3.2, torus->getCoefficients()[PolynomialSurface::getTermIndex(4, 2, 0, 0)]);
    EXPECT_DOUBLE_EQ(-1.7, bodies.get(1)->getAffinePlacement().get(0, 3));

    // Action
    const bool intersects1 = bodies.get(1)->doIntersectionFirstHit(
        Ray::fromAffine(Vector3Dd(-6, 0, 0.5), Vector3Dd(1, 0, 0)), &hit);

    // Assert
    ASSERT_TRUE(intersects1);
    EXPECT_NEAR(6 - 1.7 - 1.6, hit.getHitDistance(), 1e-9);
    EXPECT_NEAR(-1, hit.normal.x(), 1e-9);
    ASSERT_NE(nullptr, saddle);
    ASSERT_EQ(2, saddle->getLeafCount());
    EXPECT_NE(nullptr, dynamic_cast<const PolynomialSurface*>(saddle->getLeaf(0)->getGeometry()));

    // Action
    // Below the saddle (z < 0 on its x = 0 line) the cut sphere is solid.
    hit.reset(RayHit::DETAIL_POINT);
    const bool intersects2 = saddle->doIntersectionFirstHit(
        Ray::fromAffine(Vector3Dd(1.7, -5, -0.3), Vector3Dd(0, 1, 0)), &hit);

    // Assert
    ASSERT_TRUE(intersects2);
    EXPECT_NEAR(5 - std::sqrt(1.21 - 0.25), hit.getHitDistance(), 1e-9);
}

TEST(ReaderMitSceneTest, MalformedPolyAndTransformLinesAreRejected) {
    // 1. Arrange
    const char* bodies[7] = {"poly 8\nend\n", "poly 3\nterm 1 2 2 0\nend\n",
        "poly 2\nterm 1 2 0 0\n", "poly 2 fast\nend\n", "poly 2\nsphere 0 0 0 1\nend\n",
        "transform 1 0 0 0 0 1 0 0 0 0 0 0\nsphere 0 0 0 1\n", "transform 1 0 0 0 0 1 0 0 0 0 1 0\n"};
    const std::string path = testing::TempDir() + "reader_mit_poly_malformed.ray";

    // Action / Assert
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

TEST(ReaderMitSceneTest, given_mitSurfaceWithIndex_when_reading_then_materialKeepsIt) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/glass_lens.ray", &scene);

    // Action
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();

    // Assert
    ASSERT_EQ(3, bodies.size());
    EXPECT_DOUBLE_EQ(0.0, bodies.get(1)->getMaterial()->getRefractionCoefficient());
    EXPECT_DOUBLE_EQ(0.9, bodies.get(2)->getMaterial()->getRefractionCoefficient());
    EXPECT_DOUBLE_EQ(1.5, bodies.get(2)->getMaterial()->getIndexOfRefraction());
}

TEST(ReaderMitSceneTest, PatchSceneBuildsDomeAndSheet) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/bezier_patches.ray", &scene);
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(6, bodies.size());
    const SubdividedBezierPatch* quadrant = dynamic_cast<const SubdividedBezierPatch*>(bodies.get(1)->getGeometry());
    ASSERT_NE(nullptr, quadrant);
    // Straight down onto the dome's pole at height 1.4.
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    bool found = false;

    // Action
    const SubdividedBezierPatch* sheet = dynamic_cast<const SubdividedBezierPatch*>(bodies.get(5)->getGeometry());

    // Assert
    ASSERT_NE(nullptr, sheet);
    EXPECT_EQ(BezierPatchSubdivision::PrecomputedGrid, quadrant->getSubdivision());
    EXPECT_EQ(10, quadrant->getUSteps());
    EXPECT_EQ(BezierPatchSubdivision::AdaptiveTree, sheet->getSubdivision());

    // Action
    for (long i = 1; i <= 4 && !found; ++i) {
        found = bodies.get(i)->doIntersectionFirstHit(Ray::fromAffine(Vector3Dd(-1.52, 0.03, 5), Vector3Dd(0, 0, -1)), &hit);
    }

    // Assert
    ASSERT_TRUE(found);
    EXPECT_NEAR(5 - 1.4, hit.getHitDistance(), 0.02);
    EXPECT_GT(hit.normal.z(), 0.9);
}

TEST(ReaderMitSceneTest, MalformedPatchBlocksAreRejected) {
    // 1. Arrange
    std::string controls;
    for (int i = 0; i < 16; ++i) controls += "control " + std::to_string(i % 4) + " " + std::to_string(i / 4) + " 0\n";
    const std::string bodies[6] = {"patch curved 4 4\n" + controls + "end\n", "patch grid 0 4\n" + controls + "end\n",
        "patch grid 4 4\ncontrol 0 0 0\nend\n", "patch grid 4 4\n" + controls + "control 0 0 0\nend\n",
        "patch tree 3 3 flatness\n" + controls + "end\n", "csg union\npatch grid 2 2\n" + controls + "end\nend\n"};
    const std::string camera = "eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n";
    const std::string path = testing::TempDir() + "reader_mit_patch_malformed.ray";
    SimpleScene validScene;
    ReaderMitScene validReader;

    // Action / Assert
    for (int i = 0; i < 6; ++i) {
        FILE* file = fopen(path.c_str(), "w");
        ASSERT_NE(nullptr, file);
        fputs((camera + bodies[i]).c_str(), file); fclose(file);
        SimpleScene scene;
        ReaderMitScene reader;
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), java::Exception) << i;
    }

    // Action
    FILE* file = fopen(path.c_str(), "w");
    fputs((camera + "patch tree 3 3 flatness 0.05\n" + controls + "end\n").c_str(), file);
    fclose(file);
    validReader.importEnvironment(path.c_str(), &validScene);
    std::remove(path.c_str());

    // Assert
    ASSERT_EQ(1, validScene.getSimpleBodies().size());
}

namespace {

/** Writes the text as a file of the temporary folder. */
std::string writeTempFile(const char* name, const char* text)
{
    const std::string path = testing::TempDir() + name;
    FILE* file = fopen(path.c_str(), "w");
    if ( file != nullptr ) {
        fputs(text, file);
        fclose(file);
    }
    return path;
}

/** Reads the scene of the lines, written as a file of the temporary folder. */
void readLines(const char* name, const char* lines, SimpleScene* scene)
{
    const std::string path = writeTempFile(name, lines);
    ReaderMitScene reader;
    try {
        reader.importEnvironment(path.c_str(), scene);
    }
    catch ( ... ) {
        std::remove(path.c_str());
        throw;
    }
    std::remove(path.c_str());
}

/** Expects each of the scenes to be rejected. */
void expectRejected(const char* name, const char* const* scenes, int count)
{
    for ( int i = 0; i < count; ++i ) {
        const std::string path = writeTempFile(name, scenes[i]);
        SimpleScene scene;
        ReaderMitScene reader;

        // Action / Assert
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), java::Exception) << i;
        std::remove(path.c_str());
    }
}

void expectMinMax(const Geometry* geometry, const double expected[6])
{
    double* minMax = geometry->getMinMax();
    for ( int i = 0; i < 6; ++i ) {
        EXPECT_NEAR(expected[i], minMax[i], 1e-12) << i;
    }
    delete[] minMax;
}

}

TEST(ReaderMitSceneTest, given_blobScene_when_reading_then_buildsItsBlobs) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;

    // Action
    reader.importEnvironment(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/blob_molecule.ray", &scene);

    // Assert
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3, bodies.size());
    const BlobSolid* atoms = dynamic_cast<const BlobSolid*>(bodies.get(1)->getGeometry());
    ASSERT_NE(nullptr, atoms);
    EXPECT_DOUBLE_EQ(0.6, atoms->getThreshold());
    EXPECT_FALSE(atoms->usesSturmSequences());
    EXPECT_EQ(4, atoms->getComponentCount());
    EXPECT_DOUBLE_EQ(-0.6, atoms->getComponent(3).getStrength());
    EXPECT_DOUBLE_EQ(0.7, atoms->getComponent(3).getRadius());
    EXPECT_DOUBLE_EQ(-0.9, atoms->getComponent(3).getCenter().y());
    const CsgBody* cut = dynamic_cast<const CsgBody*>(bodies.get(2));
    ASSERT_NE(nullptr, cut);
    ASSERT_EQ(2, cut->getLeafCount());
    const BlobSolid* chain = dynamic_cast<const BlobSolid*>(cut->getLeaf(0)->getGeometry());
    ASSERT_NE(nullptr, chain);
    EXPECT_DOUBLE_EQ(0.5, chain->getThreshold());
    EXPECT_TRUE(chain->usesSturmSequences());
    EXPECT_EQ(4, chain->getComponentCount());
    // The transform places the csg body
    EXPECT_DOUBLE_EQ(1.6, cut->getAffinePlacement().get(0, 3));
}

TEST(ReaderMitSceneTest, given_malformedBlobLines_when_reading_then_rejectsThem) {
    // 1. Arrange
    const char* scenes[7] = {"blob\nend\n", "blob 0.5 fast\nend\n",
        "blob 0.5\ncomponent 1 1 0 0\nend\n", "blob 0.5\ncomponent 1 0 0 0 0\nend\n",
        "blob 0.5\nend\n", "blob 0.5\nsphere 0 0 0 1\nend\n", "blob 0.5\ncomponent 1 1 0 0 0\n"};

    // Action / Assert
    expectRejected("reader_mit_blob_malformed.ray", scenes, 7);
}

TEST(ReaderMitSceneTest, given_objCommand_when_reading_then_placesTheBodiesOfTheFile) {
    // 1. Arrange
    const std::string model = writeTempFile("reader_mit_obj_triangle.obj",
        "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    SimpleScene scene;

    // Action
    readLines("reader_mit_obj.ray",
        "rotation 0.3 0 0\nobj reader_mit_obj_triangle.obj 1 2 3 2\nrotation 0 0 0\n"
        "obj \"reader_mit_obj_triangle.obj\" -1 0 0\n", &scene);
    std::remove(model.c_str());

    // Assert
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(2, bodies.size());
    EXPECT_NE(nullptr, dynamic_cast<const TriangleMeshGroup*>(bodies.get(0)->getGeometry()));
    EXPECT_NE(nullptr, bodies.get(0)->getMaterial());
    EXPECT_TRUE(bodies.get(0)->getPosition() == Vector3Dd(1, 2, 3));
    EXPECT_TRUE(bodies.get(0)->getScale() == Vector3Dd(2, 2, 2));
    const Matrix4x4d rotation = Matrix4x4d().eulerAnglesRotation(0.3, 0, 0);
    for ( int row = 0; row < 4; ++row ) {
        for ( int column = 0; column < 4; ++column ) {
            EXPECT_NEAR(rotation.get(row, column), bodies.get(0)->getRotation().get(row, column), 1e-12);
        }
    }
    EXPECT_TRUE(bodies.get(1)->getPosition() == Vector3Dd(-1, 0, 0));
    EXPECT_TRUE(bodies.get(1)->getScale() == Vector3Dd(1, 1, 1));
    EXPECT_DOUBLE_EQ(1.0, bodies.get(1)->getRotation().get(0, 0));
}

TEST(ReaderMitSceneTest, given_malformedObjLines_when_reading_then_rejectsThem) {
    // 1. Arrange
    const std::string model = writeTempFile("reader_mit_obj_rejected.obj",
        "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    const char* scenes[5] = {"obj reader_mit_obj_rejected.obj 1 2\n",
        "obj reader_mit_obj_rejected.obj 1 2 3 0\n", "obj reader_mit_obj_missing.obj 0 0 0\n",
        "transform 1 0 0 0 0 1 0 0 0 0 1 0\nobj reader_mit_obj_rejected.obj 0 0 0\n",
        "csg union\nobj reader_mit_obj_rejected.obj 0 0 0\nend\n"};

    // Action / Assert
    expectRejected("reader_mit_obj_malformed.ray", scenes, 5);
    std::remove(model.c_str());
}

TEST(ReaderMitSceneTest, given_polyhedralCommands_when_reading_then_buildsPlacedSolids) {
    // 1. Arrange
    SimpleScene scene;

    // Action
    readLines("reader_mit_polyhedral.ray",
        "polybox 1 2 3 2 4 6\nappel 2 0 0 1 0.5\nappel 3 0 0 0\n", &scene);

    // Assert
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3, bodies.size());
    EXPECT_NE(nullptr, dynamic_cast<const PolyhedralBoundedSolid*>(bodies.get(0)->getGeometry()));
    const double box[6] = {-1, -2, -3, 1, 2, 3};
    expectMinMax(bodies.get(0)->getGeometry(), box);
    EXPECT_TRUE(bodies.get(0)->getPosition() == Vector3Dd(1, 2, 3));
    // The APPEL objects are centered on the origin.
    double* appel = bodies.get(1)->getGeometry()->getMinMax();
    EXPECT_NEAR(0, appel[0] + appel[3], 1e-12);
    EXPECT_NEAR(0, appel[1] + appel[4], 1e-12);
    EXPECT_NEAR(0, appel[2] + appel[5], 1e-12);
    delete[] appel;
    EXPECT_TRUE(bodies.get(1)->getPosition() == Vector3Dd(0, 0, 1));
    EXPECT_TRUE(bodies.get(1)->getScale() == Vector3Dd(0.5, 0.5, 0.5));
    EXPECT_TRUE(bodies.get(2)->getScale() == Vector3Dd(1, 1, 1));
}

TEST(ReaderMitSceneTest, given_cubeCylinderAndSmoothPatch_when_reading_then_buildsTheirBodies) {
    // 1. Arrange
    std::string lines = "cube 1 2 3 2\ncylinder 0 0 1 1 0.5 2\npatch smooth 3 5\n";
    for (int i = 0; i < 16; ++i) lines += "control " + std::to_string(i % 4) + " " + std::to_string(i / 4) + " 0\n";
    lines += "end\n";
    SimpleScene scene;

    // Action
    readLines("reader_mit_cube_cylinder.ray", lines.c_str(), &scene);

    // Assert
    java::ArrayList<SimpleBody*>& bodies = scene.getSimpleBodies();
    ASSERT_EQ(3, bodies.size());
    const Box* cube = dynamic_cast<const Box*>(bodies.get(0)->getGeometry());
    ASSERT_NE(nullptr, cube);
    EXPECT_TRUE(cube->getSize() == Vector3Dd(2, 2, 2));
    EXPECT_TRUE(bodies.get(0)->getPosition() == Vector3Dd(1, 2, 3));
    const Cone* cylinder = dynamic_cast<const Cone*>(bodies.get(1)->getGeometry());
    ASSERT_NE(nullptr, cylinder);
    EXPECT_DOUBLE_EQ(1.0, cylinder->getBottomRadius());
    EXPECT_DOUBLE_EQ(0.5, cylinder->getTopRadius());
    EXPECT_DOUBLE_EQ(2.0, cylinder->getHeight());
    EXPECT_TRUE(bodies.get(1)->getPosition() == Vector3Dd(0, 0, 1));
    const SubdividedBezierPatch* patch = dynamic_cast<const SubdividedBezierPatch*>(bodies.get(2)->getGeometry());
    ASSERT_NE(nullptr, patch);
    EXPECT_EQ(BezierPatchSubdivision::SmoothGrid, patch->getSubdivision());
    EXPECT_EQ(3, patch->getUSteps());
    EXPECT_EQ(5, patch->getVSteps());
}

TEST(ReaderMitSceneTest, given_malformedPolyhedralLines_when_reading_then_rejectsThem) {
    // 1. Arrange
    const char* scenes[6] = {"polybox 0 0 0 1 1 0\n", "polybox 0 0 0 1 1\n", "appel 1 0 0\n",
        "appel 2 0 0 0 -1\n", "appel 0 0 0 0\n", "csg union\npolybox 0 0 0 1 1 1\nend\n"};

    // Action / Assert
    expectRejected("reader_mit_polyhedral_malformed.ray", scenes, 6);
}

TEST(ReaderMitSceneTest, given_blocksWithCommandsOfOtherBlocks_when_reading_then_rejectsThem) {
    // 1. Arrange
    const char* scenes[6] = {"triangles\nv 0 0 0\nq 1 2 3 4\nend\n",
        "quads\nv 0 0 0\nf 1 2 3\nend\n", "triangles\nquads\nend\nend\n",
        "csg union\ncylinder 0 0 0 1 1 1\nsphere 0 0 0 1\nend\n",
        "csg union\nquads\nend\nend\n", "transform 1 0 0 0 0 1 0 0 0 0 1 0\nquads\nend\n"};

    // Action / Assert
    expectRejected("reader_mit_blocks_malformed.ray", scenes, 6);
}
