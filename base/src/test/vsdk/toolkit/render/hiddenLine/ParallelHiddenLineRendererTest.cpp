// C++ port of Java's ParallelHiddenLineRendererTest: the parallel Appel
// renderer draws exactly the lines of the serial one (the same lines, in the
// same order, with the same bits, and the same diagnostics), whatever the
// number of threads, the size of the blocks and the order in which the threads
// take them, and keeps the visibility-query caches of the solids consistent
// through failures, concurrent calls and the disposal of its threads. Java's
// test of an interrupted caller has no counterpart: C++ threads are not
// interrupted.
#include <cmath>
#include <cstring>
#include <gtest/gtest.h>
#include <pthread.h>
#include <unistd.h>

#include "java/io/File.h"
#include "java/lang/Exception.h"
#include "java/lang/IllegalStateException.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/io/geometry/stepCad/reader/StepReader.h"
#include "vsdk/toolkit/media/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/Calligraphic3DBuffer.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"
#include "vsdk/toolkit/render/hiddenLine/ParallelHiddenLineRenderer.h"

namespace {

const double PI = 3.14159265358979323846;

// threads (0: one per processor), edges per block, scheduling seed
const int CONFIGURATIONS[5][3] = {
    {1, 0, 0}, {2, 1, 0}, {4, 7, 99}, {0, 0, 0}, {0, 3, 12345}
};

double toRadians(double degrees)
{
    return degrees * PI / 180.0;
}

/**
An empty solid whose quantitative invisibility fails after a number of
queries: a body of it in a scene makes the processing of edges fail.
*/
class FailingSolid : public PolyhedralBoundedSolid {
private:
    java::AtomicLong remainingQueries;

public:
    explicit FailingSolid(int queries) : remainingQueries(queries) {}

    virtual int computeQuantitativeInvisibility(const Vector3Dd& origin,
                                                const Vector3Dd& p) override
    {
        (void)origin;
        (void)p;
        if ( remainingQueries.decrementAndGet() < 0 ) {
            throw java::IllegalStateException("Injected failure");
        }
        return 0;
    }
};

/** The bodies of a test and the solids they share, deleted with it */
class TestScene {
private:
    TestScene(const TestScene& other);
    TestScene& operator=(const TestScene& other);

public:
    java::ArrayList<SimpleBody*> bodies;
    java::ArrayList<Geometry*> geometries;

    TestScene() {}

    ~TestScene()
    {
        for ( long int i = 0; i < bodies.size(); i++ ) {
            delete bodies.get(i);
        }
        for ( long int i = 0; i < geometries.size(); i++ ) {
            delete geometries.get(i);
        }
    }

    Geometry* own(Geometry* geometry)
    {
        geometries.add(geometry);
        return geometry;
    }

    SimpleBody* add(Geometry* geometry, const Matrix4x4d& rotation,
                    const Vector3Dd& position, const Vector3Dd* scale)
    {
        SimpleBody* body = new SimpleBody();
        body->setGeometryReference(geometry);
        body->setPosition(position);
        body->setRotation(rotation);
        body->setRotationInverse(rotation.inverse());
        if ( scale != 0 ) {
            body->setScale(*scale);
        }
        bodies.add(body);
        return body;
    }
};

/** Three line buffers: contour, visible and hidden lines */
class LineSets {
private:
    LineSets(const LineSets& other);
    LineSets& operator=(const LineSets& other);

public:
    Calligraphic2DBuffer lines[3];

    LineSets() {}
};

/** Free line buffers, deleted with it */
class FreeLineSets {
private:
    FreeLineSets(const FreeLineSets& other);
    FreeLineSets& operator=(const FreeLineSets& other);

public:
    java::ArrayList<Calligraphic2DBuffer*> sets;

    explicit FreeLineSets(int n)
    {
        for ( int i = 0; i < n; i++ ) {
            sets.add(new Calligraphic2DBuffer());
        }
    }

    ~FreeLineSets()
    {
        for ( long int i = 0; i < sets.size(); i++ ) {
            delete sets.get(i);
        }
    }
};

/** The rotation Rz * Rx * Ry of the angles about z, x and y, in degrees. */
Matrix4x4d rotation(double z, double x, double y)
{
    return Matrix4x4d().axisRotation(toRadians(z), 0, 0, 1)
        .multiply(Matrix4x4d().axisRotation(toRadians(x), 1, 0, 0))
        .multiply(Matrix4x4d().axisRotation(toRadians(y), 0, 1, 0));
}

Camera createFeaturedCamera()
{
    Camera camera;
    camera.setPosition(Vector3Dd(2.0, -1.0, 2.0));
    camera.setRotation(Matrix4x4d().eulerAnglesRotation(toRadians(135.0),
        toRadians(-35.0), 0.0));
    camera.updateVectors();
    return camera;
}

/**
A perspective camera, or an orthogonal one moved far back along its viewing
direction, with its planes, for the lines of sight of the quantitative
invisibility (as the scene editor does).
*/
Camera createFarCamera(bool orthogonal)
{
    Camera camera;
    camera.setPosition(Vector3Dd(4.0, -2.4, 3.2));
    camera.setRotation(Matrix4x4d().eulerAnglesRotation(toRadians(149.0),
        toRadians(-38.0), 0.0));
    camera.updateVectors();
    if ( !orthogonal ) {
        return camera;
    }
    double distance = 1000.0;
    camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    Camera eye(camera);
    Vector3Dd front = camera.getFront().normalized();
    eye.setPosition(camera.getPosition().subtract(front.multiply(distance)));
    eye.setNearPlaneDistance(camera.getNearPlaneDistance() + distance);
    eye.setFarPlaneDistance(camera.getFarPlaneDistance() + distance);
    return eye;
}

/**
Two bodies sharing one solid, with distinct rotations, positions and a
nonuniform scale, and a third solid; they occlude each other.
*/
void createOccludingBodies(TestScene& scene)
{
    Geometry* shared = scene.own(
        SimpleTestGeometryLibrary::createTestObjectMANT1986_1());
    Geometry* other = scene.own(
        SimpleTestGeometryLibrary::createTestObjectAPPE1967_1());
    Vector3Dd scale1(0.7, 1.3, 0.5);
    Vector3Dd scale2(0.5, 0.5, 0.5);
    scene.add(shared, rotation(10, 5, 0), Vector3Dd(), 0);
    scene.add(shared, rotation(-35, 0, 20), Vector3Dd(0.4, 0.6, 0.1), &scale1);
    scene.add(other, Matrix4x4d(), Vector3Dd(-0.5, 0.3, -0.2), &scale2);
}

/** A grid of free lines through the bodies, and its axes */
void createGrid(java::ArrayList<Calligraphic3DBuffer*>& sets)
{
    Calligraphic3DBuffer* grid = new Calligraphic3DBuffer();
    Calligraphic3DBuffer* axes = new Calligraphic3DBuffer();

    for ( int i = 0; i <= 14; i++ ) {
        double c = -1.4 + 0.2 * i;
        Calligraphic3DBuffer* target = i == 7 ? axes : grid;
        target->add3DLine(Vector3Dd(c, -1.4, 0.05), Vector3Dd(c, 1.4, 0.05));
        target->add3DLine(Vector3Dd(-1.4, c, 0.05), Vector3Dd(1.4, c, 0.05));
    }
    sets.add(grid);
    sets.add(axes);
}

ParallelHiddenLineRenderer* createRenderer(const int configuration[3])
{
    ParallelHiddenLineRenderer* renderer = configuration[0] > 0 ?
        new ParallelHiddenLineRenderer(configuration[0]) :
        new ParallelHiddenLineRenderer();
    renderer->setEdgesPerBlock(configuration[1]);
    renderer->setSchedulingSeed(configuration[2]);
    return renderer;
}

java::String configurationName(const int configuration[3])
{
    return java::String::format("configuration %d %d %d", configuration[0],
        configuration[1], configuration[2]);
}

long long bitsOf(double value)
{
    long long bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

/** Same number of lines, and the same bits in each coordinate. */
void expectSameLines(const java::String& what,
                     const Calligraphic2DBuffer& expected,
                     const Calligraphic2DBuffer& actual)
{
    ASSERT_EQ(expected.getNumLines(), actual.getNumLines()) << what.c_str();
    for ( int i = 0; i < expected.getNumLines(); i++ ) {
        double e[4];
        double a[4];
        expected.get2DLine(i, e[0], e[1], e[2], e[3]);
        actual.get2DLine(i, a[0], a[1], a[2], a[3]);
        for ( int k = 0; k < 4; k++ ) {
            ASSERT_EQ(bitsOf(e[k]), bitsOf(a[k])) << what.c_str() <<
                ", line " << i;
        }
    }
}

void expectSameLineSets(const java::String& what, const LineSets& expected,
                        const LineSets& actual)
{
    const char* names[3] = {"contour", "visible", "hidden"};
    for ( int i = 0; i < 3; i++ ) {
        expectSameLines(what + ", " + names[i] + " lines", expected.lines[i],
            actual.lines[i]);
    }
}

void expectSameVector(const java::String& what, const Vector3Dd& expected,
                      const Vector3Dd& actual)
{
    ASSERT_EQ(bitsOf(expected.x()), bitsOf(actual.x())) << what.c_str();
    ASSERT_EQ(bitsOf(expected.y()), bitsOf(actual.y())) << what.c_str();
    ASSERT_EQ(bitsOf(expected.z()), bitsOf(actual.z())) << what.c_str();
}

void expectSameDump(const java::String& what,
                    const HiddenLineRenderer::AppelAlgorithmDump& expected,
                    const HiddenLineRenderer::AppelAlgorithmDump& actual)
{
    ASSERT_EQ(expected.edges.size(), actual.edges.size()) << what.c_str();
    for ( long int i = 0; i < expected.edges.size(); i++ ) {
        const HiddenLineRenderer::AppelEdgeDump& e = expected.edges.get(i);
        const HiddenLineRenderer::AppelEdgeDump& a = actual.edges.get(i);
        java::String edge = what + java::String::format(", edge dump %ld", i);
        ASSERT_EQ(e.edgeIndex, a.edgeIndex) << edge.c_str();
        ASSERT_TRUE(e.edgeTypeName.equals(a.edgeTypeName)) << edge.c_str();
        ASSERT_EQ(e.face1Id, a.face1Id) << edge.c_str();
        ASSERT_EQ(e.face2Id, a.face2Id) << edge.c_str();
        expectSameVector(edge, e.start, a.start);
        expectSameVector(edge, e.end, a.end);
        ASSERT_EQ(e.segments.size(), a.segments.size()) << edge.c_str();
        for ( long int j = 0; j < e.segments.size(); j++ ) {
            const HiddenLineRenderer::AppelSegmentDump& es = e.segments.get(j);
            const HiddenLineRenderer::AppelSegmentDump& as = a.segments.get(j);
            ASSERT_EQ(bitsOf(es.tStart), bitsOf(as.tStart)) << edge.c_str();
            ASSERT_EQ(bitsOf(es.tEnd), bitsOf(as.tEnd)) << edge.c_str();
            expectSameVector(edge, es.midpoint, as.midpoint);
            ASSERT_EQ(es.midpointQuantitativeInvisibility,
                as.midpointQuantitativeInvisibility) << edge.c_str();
            ASSERT_TRUE(es.classification.equals(as.classification)) <<
                edge.c_str();
        }
    }
}

void expectNoSolidIsQueried(TestScene& scene)
{
    for ( long int i = 0; i < scene.bodies.size(); i++ ) {
        PolyhedralBoundedSolid* solid = dynamic_cast<PolyhedralBoundedSolid*>(
            scene.bodies.get(i)->getGeometry());
        if ( solid != 0 ) {
            EXPECT_FALSE(HiddenLineRenderer::isQueryingSolid(solid));
        }
    }
}

void renderSerial(TestScene& scene, const Camera& camera, LineSets& out)
{
    HiddenLineRenderer::executeAppelAlgorithm(scene.bodies, &camera,
        &out.lines[0], &out.lines[1], &out.lines[2]);
}

void renderParallel(ParallelHiddenLineRenderer& renderer, TestScene& scene,
                    const Camera& camera, LineSets& out)
{
    renderer.executeAppelAlgorithm(scene.bodies, &camera, &out.lines[0],
        &out.lines[1], &out.lines[2]);
}

} // namespace

TEST(ParallelHiddenLineRendererTest, RotatedKurlanderBowlLinesAreTheSerialOnes) {
    // 1. Arrange
    java::File file(VITRAL_REPOSITORY_ROOT "/etc/solids/kurlanderBowl.step");
    PolyhedralBoundedSolid* bowl = StepReader::readSolid(&file);
    ASSERT_TRUE(bowl != 0);
    const int rotations[2][3] = {{0, 0, 0}, {45, 30, 10}};

    for ( int r = 0; r < 2; r++ ) {
        TestScene scene;
        scene.add(bowl, rotation(rotations[r][0], rotations[r][1],
            rotations[r][2]), Vector3Dd(), 0);
        Camera camera = createFeaturedCamera();
        LineSets expected;
        renderSerial(scene, camera, expected);

        for ( int c = 0; c < 5; c++ ) {
            ParallelHiddenLineRenderer* renderer = createRenderer(CONFIGURATIONS[c]);
            LineSets lines;

            // Action
            renderParallel(*renderer, scene, camera, lines);
            delete renderer;

            // Assert
            expectSameLineSets(java::String::format("bowl %d %d %d, ",
                rotations[r][0], rotations[r][1], rotations[r][2]) +
                configurationName(CONFIGURATIONS[c]), expected, lines);
        }
    }
    delete bowl;
}

TEST(ParallelHiddenLineRendererTest, BodiesSharingGeometryLinesFreeLinesAndDiagnosticsAreTheSerialOnes) {
    // 1. Arrange
    TestScene scene;
    createOccludingBodies(scene);
    java::ArrayList<Calligraphic3DBuffer*> freeLines;
    createGrid(freeLines);

    for ( int orthogonal = 0; orthogonal < 2; orthogonal++ ) {
        Camera camera = createFarCamera(orthogonal == 1);
        LineSets expected;
        FreeLineSets expectedFreeVisible(2);
        FreeLineSets expectedFreeHidden(2);
        HiddenLineRenderer::executeAppelAlgorithm(scene.bodies, &camera,
            &expected.lines[0], &expected.lines[1], &expected.lines[2],
            freeLines, expectedFreeVisible.sets, expectedFreeHidden.sets);
        HiddenLineRenderer::AppelAlgorithmDump expectedDump;
        LineSets unused;
        HiddenLineRenderer::executeAppelAlgorithmWithDiagnostics(scene.bodies,
            &camera, &unused.lines[0], &unused.lines[1], &unused.lines[2],
            expectedDump);

        for ( int c = 0; c < 5; c++ ) {
            ParallelHiddenLineRenderer* renderer = createRenderer(CONFIGURATIONS[c]);
            LineSets lines;
            FreeLineSets freeVisible(2);
            FreeLineSets freeHidden(2);
            HiddenLineRenderer::AppelAlgorithmDump dump;
            LineSets unusedToo;

            // Action
            renderer->executeAppelAlgorithm(scene.bodies, &camera,
                &lines.lines[0], &lines.lines[1], &lines.lines[2], freeLines,
                freeVisible.sets, freeHidden.sets);
            renderer->executeAppelAlgorithmWithDiagnostics(scene.bodies,
                &camera, &unusedToo.lines[0], &unusedToo.lines[1],
                &unusedToo.lines[2], dump);
            delete renderer;

            // Assert
            java::String what = configurationName(CONFIGURATIONS[c]);
            expectSameLineSets(what, expected, lines);
            for ( int i = 0; i < 2; i++ ) {
                expectSameLines(what + java::String::format(
                    ", visible free lines %d", i),
                    *expectedFreeVisible.sets.get(i), *freeVisible.sets.get(i));
                expectSameLines(what + java::String::format(
                    ", hidden free lines %d", i),
                    *expectedFreeHidden.sets.get(i), *freeHidden.sets.get(i));
            }
            expectSameDump(what, expectedDump, dump);
        }
    }
    for ( long int i = 0; i < freeLines.size(); i++ ) {
        delete freeLines.get(i);
    }
}

TEST(ParallelHiddenLineRendererTest, OneLargeSolidIsDividedInBlocks) {
    // 1. Arrange
    TestScene scene;
    Sphere sphereGeometry(1.0);
    Geometry* sphere = scene.own(
        sphereGeometry.exportToPolyhedralBoundedSolid(64, 32));
    Vector3Dd scale(1.0, 0.8, 1.2);
    scene.add(sphere, rotation(15, 20, 0), Vector3Dd(), &scale);
    Camera camera = createFarCamera(false);
    LineSets expected;
    renderSerial(scene, camera, expected);
    ParallelHiddenLineRenderer renderer(4);
    LineSets lines;

    // Action
    renderParallel(renderer, scene, camera, lines);
    renderer.dispose();

    // Assert
    expectSameLineSets("sphere", expected, lines);
    EXPECT_GT(renderer.getLastTimings().getNumberOfBlocks(), 1);
    EXPECT_EQ(4, renderer.getLastTimings().getNumberOfWorkers());
    EXPECT_EQ(static_cast<PolyhedralBoundedSolid*>(sphere)->getEdgesList().size(),
        renderer.getLastTimings().getNumberOfEdges());
}

TEST(ParallelHiddenLineRendererTest, EmptySceneKeepsTheLinesOfTheBuffers) {
    // 1. Arrange
    ParallelHiddenLineRenderer renderer(2);
    TestScene scene;
    LineSets lines;
    lines.lines[0].add2DLine(0.5, 0.25, -0.5, -0.25);
    Camera camera = createFeaturedCamera();

    // Action
    renderParallel(renderer, scene, camera, lines);
    renderer.dispose();

    // Assert
    EXPECT_EQ(1, lines.lines[0].getNumLines());
    EXPECT_EQ(0, lines.lines[1].getNumLines());
    EXPECT_EQ(0, lines.lines[2].getNumLines());
    EXPECT_EQ(0, renderer.getLastTimings().getNumberOfEdges());
}

TEST(ParallelHiddenLineRendererTest, BodyWithoutBoundaryRepresentationIsProcessedOnTheCallerThread) {
    // 1. Arrange
    TestScene scene;
    Geometry* box = scene.own(new Box(Vector3Dd(0.6, 0.4, 0.3)));
    scene.add(box, rotation(20, 0, 0), Vector3Dd(0.2, 0.1, 0.0), 0);
    Geometry* solid = scene.own(
        SimpleTestGeometryLibrary::createTestObjectAPPE1967_1());
    scene.add(solid, Matrix4x4d(), Vector3Dd(-0.5, 0.3, -0.2), 0);
    Camera camera = createFarCamera(false);
    LineSets expected;
    renderSerial(scene, camera, expected);
    ParallelHiddenLineRenderer renderer(4);
    renderer.setEdgesPerBlock(1);
    LineSets lines;

    // Action
    renderParallel(renderer, scene, camera, lines);
    renderer.dispose();

    // Assert
    expectSameLineSets("mixed geometry", expected, lines);
    EXPECT_EQ(0, renderer.getLastTimings().getNumberOfBlocks());
}

TEST(ParallelHiddenLineRendererTest, RepeatedFramesAndDisposalKeepTheLinesAndReleaseTheCaches) {
    // 1. Arrange
    TestScene scene;
    createOccludingBodies(scene);
    Camera camera = createFarCamera(false);
    LineSets expected;
    renderSerial(scene, camera, expected);
    ParallelHiddenLineRenderer renderer(3);
    renderer.setEdgesPerBlock(4);

    for ( int frame = 0; frame < 4; frame++ ) {
        LineSets lines;

        // Action
        renderParallel(renderer, scene, camera, lines);
        if ( frame == 1 ) {
            renderer.dispose();
        }

        // Assert
        expectSameLineSets(java::String::format("frame %d", frame), expected,
            lines);
        expectNoSolidIsQueried(scene);
    }
    renderer.dispose();
}

namespace {

class ConcurrentRequest {
public:
    int request;
    TestScene* scene;
    ParallelHiddenLineRenderer* renderer;
    LineSets* lines;
    bool failed;
};

void* runConcurrentRequest(void* argument)
{
    ConcurrentRequest* data = static_cast<ConcurrentRequest*>(argument);
    try {
        for ( int repetition = 0; repetition < 3; repetition++ ) {
            Camera camera = createFarCamera(false);
            LineSets own;
            if ( data->request % 3 == 0 ) {
                // Serial requests share the solids too
                renderSerial(*data->scene, camera, own);
            }
            else {
                renderParallel(*data->renderer, *data->scene, camera, own);
            }
            for ( int i = 0; i < 3; i++ ) {
                data->lines->lines[i].init();
                data->lines->lines[i].append(own.lines[i]);
            }
        }
    }
    catch ( ... ) {
        data->failed = true;
    }
    return 0;
}

} // namespace

TEST(ParallelHiddenLineRendererTest, ConcurrentRequestsSharingASolidGetTheSerialLines) {
    // 1. Arrange
    TestScene scene;
    createOccludingBodies(scene);
    Camera camera = createFarCamera(false);
    LineSets expected;
    renderSerial(scene, camera, expected);
    ParallelHiddenLineRenderer renderer(4);
    renderer.setEdgesPerBlock(2);
    const int numberOfRequests = 6;
    LineSets lines[numberOfRequests];
    ConcurrentRequest requests[numberOfRequests];
    pthread_t threads[numberOfRequests];

    // Action
    for ( int i = 0; i < numberOfRequests; i++ ) {
        requests[i].request = i;
        requests[i].scene = &scene;
        requests[i].renderer = &renderer;
        requests[i].lines = &lines[i];
        requests[i].failed = false;
        pthread_create(&threads[i], 0, runConcurrentRequest, &requests[i]);
    }
    for ( int i = 0; i < numberOfRequests; i++ ) {
        pthread_join(threads[i], 0);
    }
    renderer.dispose();

    // Assert
    for ( int i = 0; i < numberOfRequests; i++ ) {
        EXPECT_FALSE(requests[i].failed);
        expectSameLineSets(java::String::format("request %d", i), expected,
            lines[i]);
    }
    expectNoSolidIsQueried(scene);
}

TEST(ParallelHiddenLineRendererTest, FailingBlockFailsWithoutPartialLinesAndReleasesCaches) {
    // 1. Arrange
    TestScene scene;
    createOccludingBodies(scene);
    Geometry* failing = scene.own(new FailingSolid(40));
    scene.add(failing, Matrix4x4d(), Vector3Dd(), 0);
    ParallelHiddenLineRenderer renderer(4);
    renderer.setEdgesPerBlock(2);
    LineSets lines;
    lines.lines[1].add2DLine(0.1, 0.2, 0.3, 0.4);
    Camera camera = createFarCamera(false);
    bool thrown = false;

    // Action
    try {
        renderParallel(renderer, scene, camera, lines);
    }
    catch ( const java::IllegalStateException& ) {
        thrown = true;
    }

    // Assert
    EXPECT_TRUE(thrown);
    EXPECT_EQ(0, lines.lines[0].getNumLines());
    EXPECT_EQ(1, lines.lines[1].getNumLines());
    EXPECT_EQ(0, lines.lines[2].getNumLines());
    expectNoSolidIsQueried(scene);

    // The renderer keeps working after the failure
    TestScene healthy;
    createOccludingBodies(healthy);
    LineSets expected;
    renderSerial(healthy, camera, expected);
    LineSets after;
    renderParallel(renderer, healthy, camera, after);
    renderer.dispose();
    expectSameLineSets("after a failure", expected, after);
}

namespace {

class DisposedRendering {
public:
    ParallelHiddenLineRenderer* renderer;
    TestScene* scene;
    LineSets* lines;
    bool failed;
    bool failedOtherwise;
};

void* runDisposedRendering(void* argument)
{
    DisposedRendering* data = static_cast<DisposedRendering*>(argument);
    try {
        renderParallel(*data->renderer, *data->scene, createFarCamera(false),
            *data->lines);
    }
    catch ( const java::IllegalStateException& ) {
        data->failed = true;
    }
    catch ( ... ) {
        data->failedOtherwise = true;
    }
    return 0;
}

} // namespace

TEST(ParallelHiddenLineRendererTest, DisposalDuringARenderingLeavesItCompleteOrFailedAndReleasesCaches) {
    // 1. Arrange
    TestScene scene;
    Sphere sphereGeometry(1.0);
    Geometry* sphere = scene.own(
        sphereGeometry.exportToPolyhedralBoundedSolid(48, 24));
    scene.add(sphere, rotation(15, 20, 0), Vector3Dd(), 0);
    Camera camera = createFarCamera(false);
    LineSets expected;
    renderSerial(scene, camera, expected);
    ParallelHiddenLineRenderer renderer(2);
    renderer.setEdgesPerBlock(8);
    LineSets lines;
    DisposedRendering data;
    data.renderer = &renderer;
    data.scene = &scene;
    data.lines = &lines;
    data.failed = false;
    data.failedOtherwise = false;
    pthread_t rendering;

    // Action
    pthread_create(&rendering, 0, runDisposedRendering, &data);
    usleep(20000);
    renderer.dispose();
    pthread_join(rendering, 0);

    // Assert
    EXPECT_FALSE(data.failedOtherwise);
    if ( !data.failed ) {
        expectSameLineSets("completed", expected, lines);
    }
    else {
        EXPECT_EQ(0, lines.lines[0].getNumLines());
        EXPECT_EQ(0, lines.lines[1].getNumLines());
        EXPECT_EQ(0, lines.lines[2].getNumLines());
    }
    expectNoSolidIsQueried(scene);
    LineSets again;
    renderParallel(renderer, scene, camera, again);
    renderer.dispose();
    expectSameLineSets("after the disposal", expected, again);
}
