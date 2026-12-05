#ifndef __PARALLEL_HIDDEN_LINE_RENDERER__
#define __PARALLEL_HIDDEN_LINE_RENDERER__

#include <pthread.h>

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"
#include "vsdk/toolkit/render/hiddenLine/ParallelHiddenLineTimings.h"

namespace java {
class ExecutorService;
}
class Calligraphic2DBuffer;
class Calligraphic3DBuffer;
class Camera;
class SimpleBody;
class _AppelRenderGeneration;
class _ParallelHiddenLineBlock;

/**
Hidden line rendering by the algorithm of [APPE1967], as
`HiddenLineRenderer`, with several threads. Its results are the same lines,
in the same order, with the same values, and the same diagnostics.

Once a rendering is prepared (the edge cache, the contour cache and the
visibility-query caches of the solids, see `HiddenLineRenderer`), its edges
are independent: each one is split where contours cross it and each piece
is classified by the quantitative invisibility of its midpoint against the
whole scene. So the edges, not the scene, are divided: the ordered edge
cache is cut in contiguous blocks, the threads take the next pending block
when they finish one (so one large solid also uses all the threads), and
each block writes its segments in buffers of its own. When every block is
done, the caller's thread appends the blocks, in their order, to the
caller's buffers. Free lines (see `HiddenLineRenderer`) are then processed
on the caller's thread, as the serial renderer does.

Scenes with a body whose geometry is not a `PolyhedralBoundedSolid` (i.e. a
`Box`, which answers the quantitative invisibility by itself), and scenes too
small to be worth dividing, are processed on the caller's thread, with the
same code. Without POSIX threads (`VITRAL_WITH_POSIX_THREADS`), the pool runs
each block in the caller's thread.

While a rendering runs, the visibility-query caches of its solids are in use:
renderings sharing a solid (serial or parallel) wait for each other, and the
solids, the bodies and the camera must not be edited until the call returns
(see `HiddenLineRenderer::isQueryingSolid`). A failure of any block stops the
pending ones; the call waits for the running ones, releases the caches and
throws `java::IllegalStateException`, leaving the caller's buffers as they
were.

The threads are created once and reused by every call, so this class suits
interactive use (one drawing per frame); `dispose` (and the destructor) stops
them. A call blocks its thread. Unlike Java, the configuration methods are not
synchronized: call them from the thread that calls `executeAppelAlgorithm`;
`dispose` may be called from another thread while a call runs (it then
fails, after its running blocks finish).

C++ counterpart of Java's `vsdk.toolkit.render.hiddenLine.ParallelHiddenLineRenderer`.
*/
class ParallelHiddenLineRenderer {
private:
    /** Blocks per thread: more blocks balance the load better */
    static const int BLOCKS_PER_THREAD = 8;
    /**
    Fewer edges per block do not pay for their scheduling. Measured on 72
    processors (rotated kurlanderBowl, 3396 edges, and a 64x32 sphere, 4032
    edges): 16 edges per block beat 32 by 17 to 20% on the bowl, tie on the
    sphere, and 4 make merging the blocks cost more than it saves.
    */
    static const int MINIMUM_EDGES_PER_BLOCK = 16;

    int numberOfThreads;
    java::ExecutorService* executorService;
    /// Guards `executorService` between the calls and `dispose`
    pthread_mutex_t executorMutex;
    /// Edges per block, or 0 to choose them from the scene
    int edgesPerBlock;
    /// Order of the blocks in the queue: 0 for their order, otherwise the
    /// seed of a random order
    long long schedulingSeed;
    ParallelHiddenLineTimings lastTimings;
    /// Guards `lastTimings`, written by concurrent calls (Java: `synchronized`)
    mutable pthread_mutex_t timingsMutex;

    void setLastTimings(const ParallelHiddenLineTimings& callTimings);

    static int availableProcessors();

    void execute(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet,
        bool collectDiagnostics,
        HiddenLineRenderer::AppelAlgorithmDump& outDump,
        const java::ArrayList<Calligraphic3DBuffer*>* inFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>* outVisibleFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>* outHiddenFreeLineSets);

    void processBlocks(
        _AppelRenderGeneration& generation,
        int blockSize,
        int numberOfBlocks,
        long long seed,
        ParallelHiddenLineTimings& callTimings,
        java::ArrayList<_ParallelHiddenLineBlock*>& outResults);

    // Threads are owned: copying would share them
    ParallelHiddenLineRenderer(const ParallelHiddenLineRenderer& other);
    ParallelHiddenLineRenderer& operator=(const ParallelHiddenLineRenderer& other);

public:
    /**
    Creates a renderer with one thread per available processor.
    */
    ParallelHiddenLineRenderer();

    /**
    @param numberOfThreads number of threads to render with (at least 1)
    */
    explicit ParallelHiddenLineRenderer(int numberOfThreads);

    ~ParallelHiddenLineRenderer();

    /**
    @return number of threads used to render
    */
    int getNumberOfThreads() const;

    /**
    Selects how many edges each block has.
    @param edgesPerBlock edges per block (a block of 1 edge processes the
    edges one by one), or 0 (the default) to choose them from the size of
    the scene and the number of threads
    */
    void setEdgesPerBlock(int edgesPerBlock);

    /** @return edges per block, or 0 if chosen from the scene */
    int getEdgesPerBlock() const;

    /**
    Selects the order in which the threads take the blocks. The results are
    the same in any order (the blocks are always appended in their own
    order); a random order checks it.
    @param seed 0 (the default) to take the blocks in their order, any other
    value for a random order generated from it
    */
    void setSchedulingSeed(long long seed);

    /** @return the seed of the order of the blocks, 0 for their order */
    long long getSchedulingSeed() const;

    /**
    @return times and sizes of the last call (C++ port: a copy, since
    concurrent calls replace them)
    */
    ParallelHiddenLineTimings getLastTimings() const;

    /**
    Stops the threads. The next call creates them again.
    */
    void dispose();

    /**
    As `HiddenLineRenderer::executeAppelAlgorithm`: generates the three sets
    of lines of the bodies as seen by the camera, appended to the given
    buffers.
    */
    void executeAppelAlgorithm(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet);

    /**
    As `HiddenLineRenderer::executeAppelAlgorithm` with free lines: lines that
    are not edges of the solids, hidden by them; they are processed on the
    caller's thread, after the edges.
    */
    void executeAppelAlgorithm(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet,
        const java::ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets);

    /**
    As `HiddenLineRenderer::executeAppelAlgorithmWithDiagnostics`.
    @param outDump the diagnostics of every edge, in the order of the serial
    renderer (C++ port: an output parameter instead of the return value)
    */
    void executeAppelAlgorithmWithDiagnostics(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet,
        HiddenLineRenderer::AppelAlgorithmDump& outDump);
};

#endif
