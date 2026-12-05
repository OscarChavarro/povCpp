//= References:                                                             =
//= [APPE1967] Appel, Arthur. "The notion of quantitative invisivility and  =
//=          the machine rendering of solids". Proceedings, ACM National    =
//=          meeting 1967.                                                  =

#include <unistd.h>

#include "java/lang/Exception.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/String.h"
#include "java/lang/System.h"
#include "java/lang/Void.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "java/util/concurrent/Callable.h"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "java/util/concurrent/ExecutorService.h"
#include "java/util/concurrent/Executors.h"
#include "java/util/concurrent/Future.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/media/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/Calligraphic3DBuffer.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/render/hiddenLine/ParallelHiddenLineRenderer.h"
#include "vsdk/toolkit/render/hiddenLine/_AppelRenderGeneration.h"

/**
The result of one block of edges: its segments, diagnostics and debug
messages, written by the thread that processed it and appended by the
caller's thread once every block is done.
*/
class _ParallelHiddenLineBlock {
private:
    _ParallelHiddenLineBlock(const _ParallelHiddenLineBlock& other);
    _ParallelHiddenLineBlock& operator=(const _ParallelHiddenLineBlock& other);

public:
    Calligraphic2DBuffer visibleContourLines;
    Calligraphic2DBuffer visibleNonContourLines;
    Calligraphic2DBuffer hiddenLines;
    java::ArrayList<HiddenLineRenderer::AppelEdgeDump> edgeDumps;
    java::ArrayList<java::String> debugMessages;

    /// @param initialLines lines each buffer holds before growing
    explicit _ParallelHiddenLineBlock(int initialLines)
        : visibleContourLines(initialLines),
          visibleNonContourLines(initialLines),
          hiddenLines(initialLines),
          edgeDumps(),
          debugMessages()
    {
    }
};

namespace {

/**
Ends the visibility queries of a rendering when it goes out of scope, also
when its processing throws (after every block stopped).
*/
class ParallelHiddenLineQueryScope {
private:
    java::ArrayList<PolyhedralBoundedSolid*>& querySolids;
    const void* owner;

    ParallelHiddenLineQueryScope(const ParallelHiddenLineQueryScope& other);
    ParallelHiddenLineQueryScope& operator=(const ParallelHiddenLineQueryScope& other);

public:
    ParallelHiddenLineQueryScope(java::ArrayList<PolyhedralBoundedSolid*>& querySolids,
                                 const void* owner)
        : querySolids(querySolids), owner(owner)
    {
    }

    ~ParallelHiddenLineQueryScope()
    {
        HiddenLineRenderer::endVisibilityQueries(querySolids, owner);
    }
};

/** Deletes the results of the blocks when they go out of scope */
class ParallelHiddenLineBlocksScope {
private:
    java::ArrayList<_ParallelHiddenLineBlock*>& blocks;

    ParallelHiddenLineBlocksScope(const ParallelHiddenLineBlocksScope& other);
    ParallelHiddenLineBlocksScope& operator=(const ParallelHiddenLineBlocksScope& other);

public:
    explicit ParallelHiddenLineBlocksScope(java::ArrayList<_ParallelHiddenLineBlock*>& blocks)
        : blocks(blocks)
    {
    }

    ~ParallelHiddenLineBlocksScope()
    {
        for ( long int i = 0; i < blocks.size(); i++ ) {
            delete blocks.get(i);
            blocks.get(i) = 0;
        }
    }
};

/**
Takes pending blocks until there are none (or the call is cancelled),
processing the edges of each one, in order, into a result of its own. It
points to the state of the call, which waits for it before releasing it.
*/
class ParallelHiddenLineBlockWorker : public java::Callable<java::Void*> {
private:
    _AppelRenderGeneration* generation;
    java::ConcurrentLinkedQueue<int>* pendingBlocks;
    // Written only at the index of each block taken; read after the join
    java::ArrayList<_ParallelHiddenLineBlock*>* results;
    int blockSize;
    java::AtomicLong* cancelled;

public:
    ParallelHiddenLineBlockWorker(_AppelRenderGeneration* generation,
                                  java::ConcurrentLinkedQueue<int>* pendingBlocks,
                                  java::ArrayList<_ParallelHiddenLineBlock*>* results,
                                  int blockSize,
                                  java::AtomicLong* cancelled)
        : generation(generation),
          pendingBlocks(pendingBlocks),
          results(results),
          blockSize(blockSize),
          cancelled(cancelled)
    {
    }

    virtual java::Void* call() override
    {
        int block = 0;

        while ( cancelled->get() == 0 && pendingBlocks->poll(&block) ) {
            int firstEdge = block * blockSize;
            int endEdge = firstEdge + blockSize;
            if ( endEdge > static_cast<int>(generation->cache.size()) ) {
                endEdge = static_cast<int>(generation->cache.size());
            }
            // Room for about two segments per edge before growing
            _ParallelHiddenLineBlock* result =
                new _ParallelHiddenLineBlock(2 * (endEdge - firstEdge));
            _AppelEdgeOutput output(&result->visibleContourLines,
                &result->visibleNonContourLines, &result->hiddenLines);
            output.edgeDumps = generation->collectDiagnostics ?
                &result->edgeDumps : 0;
            output.debugMessages = &result->debugMessages;
            try {
                HiddenLineRenderer::processEdgeRange(*generation, firstEdge,
                    endEdge, output);
            }
            catch ( ... ) {
                cancelled->set(1);
                delete result;
                throw;
            }
            results->get(block) = result;
        }
        return nullptr;
    }
};

} // namespace

ParallelHiddenLineRenderer::ParallelHiddenLineRenderer()
    : numberOfThreads(availableProcessors()),
      executorService(0),
      edgesPerBlock(0),
      schedulingSeed(0),
      lastTimings()
{
    pthread_mutex_init(&executorMutex, 0);
    pthread_mutex_init(&timingsMutex, 0);
}

ParallelHiddenLineRenderer::ParallelHiddenLineRenderer(int numberOfThreads)
    : numberOfThreads(numberOfThreads),
      executorService(0),
      edgesPerBlock(0),
      schedulingSeed(0),
      lastTimings()
{
    if ( numberOfThreads <= 0 ) {
        Logger::reportMessage("ParallelHiddenLineRenderer", Logger::ERROR,
            "ParallelHiddenLineRenderer", "numberOfThreads must be > 0");
        throw java::IllegalArgumentException("numberOfThreads must be > 0");
    }
    pthread_mutex_init(&executorMutex, 0);
    pthread_mutex_init(&timingsMutex, 0);
}

ParallelHiddenLineRenderer::~ParallelHiddenLineRenderer()
{
    dispose();
    pthread_mutex_destroy(&executorMutex);
    pthread_mutex_destroy(&timingsMutex);
}

int ParallelHiddenLineRenderer::availableProcessors()
{
#ifdef VITRAL_WITH_POSIX_THREADS
    long cpuCount = sysconf(_SC_NPROCESSORS_ONLN);
    return cpuCount > 0 ? (int)cpuCount : 1;
#else
    // Without POSIX threads the pool runs each task in the caller
    return 1;
#endif
}

int ParallelHiddenLineRenderer::getNumberOfThreads() const
{
    return numberOfThreads;
}

void ParallelHiddenLineRenderer::setEdgesPerBlock(int edgesPerBlock)
{
    if ( edgesPerBlock < 0 ) {
        throw java::IllegalArgumentException("edgesPerBlock must be >= 0");
    }
    this->edgesPerBlock = edgesPerBlock;
}

int ParallelHiddenLineRenderer::getEdgesPerBlock() const
{
    return edgesPerBlock;
}

void ParallelHiddenLineRenderer::setSchedulingSeed(long long seed)
{
    schedulingSeed = seed;
}

long long ParallelHiddenLineRenderer::getSchedulingSeed() const
{
    return schedulingSeed;
}

ParallelHiddenLineTimings ParallelHiddenLineRenderer::getLastTimings() const
{
    pthread_mutex_lock(&timingsMutex);
    ParallelHiddenLineTimings copy = lastTimings;
    pthread_mutex_unlock(&timingsMutex);
    return copy;
}

void ParallelHiddenLineRenderer::setLastTimings(
    const ParallelHiddenLineTimings& callTimings)
{
    pthread_mutex_lock(&timingsMutex);
    lastTimings = callTimings;
    pthread_mutex_unlock(&timingsMutex);
}

void ParallelHiddenLineRenderer::dispose()
{
    pthread_mutex_lock(&executorMutex);
    if ( executorService != 0 ) {
        // Waits for the running blocks; the pending tasks end cancelled
        executorService->shutdownNow();
        delete executorService;
        executorService = 0;
    }
    pthread_mutex_unlock(&executorMutex);
}

void ParallelHiddenLineRenderer::executeAppelAlgorithm(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCamera,
    Calligraphic2DBuffer* outVisibleContourLineSet,
    Calligraphic2DBuffer* outVisibleNonContourLineSet,
    Calligraphic2DBuffer* outHiddenLineSet)
{
    HiddenLineRenderer::AppelAlgorithmDump unusedDump;
    execute(inSimpleBodyArray, inCamera, outVisibleContourLineSet,
        outVisibleNonContourLineSet, outHiddenLineSet, false, unusedDump,
        0, 0, 0);
}

void ParallelHiddenLineRenderer::executeAppelAlgorithm(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCamera,
    Calligraphic2DBuffer* outVisibleContourLineSet,
    Calligraphic2DBuffer* outVisibleNonContourLineSet,
    Calligraphic2DBuffer* outHiddenLineSet,
    const java::ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets)
{
    HiddenLineRenderer::AppelAlgorithmDump unusedDump;
    execute(inSimpleBodyArray, inCamera, outVisibleContourLineSet,
        outVisibleNonContourLineSet, outHiddenLineSet, false, unusedDump,
        &inFreeLineSets, &outVisibleFreeLineSets, &outHiddenFreeLineSets);
}

void ParallelHiddenLineRenderer::executeAppelAlgorithmWithDiagnostics(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCamera,
    Calligraphic2DBuffer* outVisibleContourLineSet,
    Calligraphic2DBuffer* outVisibleNonContourLineSet,
    Calligraphic2DBuffer* outHiddenLineSet,
    HiddenLineRenderer::AppelAlgorithmDump& outDump)
{
    execute(inSimpleBodyArray, inCamera, outVisibleContourLineSet,
        outVisibleNonContourLineSet, outHiddenLineSet, true, outDump,
        0, 0, 0);
}

void ParallelHiddenLineRenderer::execute(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCamera,
    Calligraphic2DBuffer* outVisibleContourLineSet,
    Calligraphic2DBuffer* outVisibleNonContourLineSet,
    Calligraphic2DBuffer* outHiddenLineSet,
    bool collectDiagnostics,
    HiddenLineRenderer::AppelAlgorithmDump& outDump,
    const java::ArrayList<Calligraphic3DBuffer*>* inFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>* outVisibleFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>* outHiddenFreeLineSets)
{
    //- 1. Validate input -------------------------------------------------
    if ( inCamera == 0 || outVisibleContourLineSet == 0 ||
         outVisibleNonContourLineSet == 0 || outHiddenLineSet == 0 ) {
        throw java::IllegalArgumentException(
            "Null camera or output buffers");
    }
    long long startTime = java::System::nanoTime();
    ParallelHiddenLineTimings callTimings;

    //- 2. Prepare the generation and its visibility-query caches ---------
    // Declared before the scopes that use it: it is deleted after them
    _AppelRenderGeneration generation;
    HiddenLineRenderer::prepareGeneration(inSimpleBodyArray, inCamera,
        collectDiagnostics, generation);
    java::ArrayList<PolyhedralBoundedSolid*> querySolids;
    HiddenLineRenderer::beginVisibilityQueries(generation, &generation,
        querySolids);
    long long preparedTime = java::System::nanoTime();
    callTimings.setPreparationNanoseconds(preparedTime - startTime);
    callTimings.setNumberOfEdges(static_cast<int>(generation.cache.size()));

    try {
        //- 7. Release the caches when no worker reads them any more ------
        ParallelHiddenLineQueryScope queries(querySolids, &generation);

        //- 3. Divide the ordered edge cache in contiguous blocks ---------
        int numberOfEdges = static_cast<int>(generation.cache.size());
        int blockSize = edgesPerBlock;
        if ( blockSize <= 0 ) {
            int blocks = numberOfThreads * BLOCKS_PER_THREAD;
            blockSize = (numberOfEdges + blocks - 1) / blocks;
            if ( blockSize < MINIMUM_EDGES_PER_BLOCK ) {
                blockSize = MINIMUM_EDGES_PER_BLOCK;
            }
        }
        int numberOfBlocks = (numberOfEdges + blockSize - 1) / blockSize;

        if ( !generation.onlyPolyhedralBoundedSolids || numberOfBlocks < 2 ) {
            // Mixed geometry or a small scene: on this thread
            _AppelEdgeOutput output(outVisibleContourLineSet,
                outVisibleNonContourLineSet, outHiddenLineSet);
            output.edgeDumps = collectDiagnostics ? &outDump.edges : 0;
            HiddenLineRenderer::processEdgeRange(generation, 0,
                numberOfEdges, output);
            callTimings.setEdgeProcessingNanoseconds(
                java::System::nanoTime() - preparedTime);
        }
        else {
            //- 4. Schedule the blocks on the pool ------------------------
            java::ArrayList<_ParallelHiddenLineBlock*> results;
            ParallelHiddenLineBlocksScope blocksScope(results);
            processBlocks(generation, blockSize, numberOfBlocks,
                schedulingSeed, callTimings, results);

            //- 6. Merge the blocks in their order ------------------------
            long long mergeStart = java::System::nanoTime();
            for ( int i = 0; i < numberOfBlocks; i++ ) {
                _ParallelHiddenLineBlock* block = results.get(i);
                outVisibleContourLineSet->append(block->visibleContourLines);
                outVisibleNonContourLineSet->append(
                    block->visibleNonContourLines);
                outHiddenLineSet->append(block->hiddenLines);
                if ( collectDiagnostics ) {
                    for ( long int j = 0; j < block->edgeDumps.size(); j++ ) {
                        outDump.edges.add(block->edgeDumps.get(j));
                    }
                }
                for ( long int j = 0; j < block->debugMessages.size(); j++ ) {
                    java::System::out.println(
                        block->debugMessages.get(j).c_str());
                }
            }
            callTimings.setMergeNanoseconds(
                java::System::nanoTime() - mergeStart);
        }

        //- Free lines, on this thread ------------------------------------
        if ( inFreeLineSets != 0 ) {
            long long freeStart = java::System::nanoTime();
            HiddenLineRenderer::processFreeLineSets(generation,
                *inFreeLineSets, *outVisibleFreeLineSets,
                *outHiddenFreeLineSets);
            callTimings.setFreeLinesNanoseconds(
                java::System::nanoTime() - freeStart);
        }
    }
    catch ( ... ) {
        callTimings.setTotalNanoseconds(java::System::nanoTime() - startTime);
        setLastTimings(callTimings);
        throw;
    }
    callTimings.setTotalNanoseconds(java::System::nanoTime() - startTime);
    setLastTimings(callTimings);
}

void ParallelHiddenLineRenderer::processBlocks(
    _AppelRenderGeneration& generation,
    int blockSize,
    int numberOfBlocks,
    long long seed,
    ParallelHiddenLineTimings& callTimings,
    java::ArrayList<_ParallelHiddenLineBlock*>& outResults)
{
    java::ArrayList<int> order;
    for ( int i = 0; i < numberOfBlocks; i++ ) {
        order.add(i);
        outResults.add(0);
    }
    if ( seed != 0 ) {
        java::Random random(seed);
        for ( int i = numberOfBlocks - 1; i > 0; i-- ) {
            int j = random.nextInt(i + 1);
            int swap = order.get(i);
            order.get(i) = order.get(j);
            order.get(j) = swap;
        }
    }
    java::ConcurrentLinkedQueue<int> pendingBlocks(order);
    java::AtomicLong cancelled(0);
    int numberOfWorkers = numberOfThreads < numberOfBlocks ?
        numberOfThreads : numberOfBlocks;
    java::ArrayList<java::Future<java::Void*> > futures;
    bool failed = false;
    java::String failure;
    long long startTime = java::System::nanoTime();

    pthread_mutex_lock(&executorMutex);
    if ( executorService == 0 ) {
        executorService = java::Executors::newFixedThreadPool(numberOfThreads);
    }
    for ( int i = 0; i < numberOfWorkers; i++ ) {
        futures.add(executorService->submit(new ParallelHiddenLineBlockWorker(
            &generation, &pendingBlocks, &outResults, blockSize, &cancelled)));
    }
    pthread_mutex_unlock(&executorMutex);

    // Wait for every submitted worker, even after a failure: none may be
    // reading the generation or the caches when they are released
    for ( long int i = 0; i < futures.size(); i++ ) {
        try {
            futures.get(i).get();
        }
        catch ( const java::Exception& e ) {
            cancelled.set(1);
            if ( !failed ) {
                failed = true;
                failure = java::String(
                    "Parallel hidden line rendering failed: ").concat(
                        e.getMessage().c_str());
            }
        }
    }
    callTimings.setEdgeProcessingNanoseconds(
        java::System::nanoTime() - startTime);
    callTimings.setNumberOfBlocks(numberOfBlocks);
    callTimings.setNumberOfWorkers(numberOfWorkers);

    if ( failed ) {
        Logger::reportMessage("ParallelHiddenLineRenderer", Logger::ERROR,
            "executeAppelAlgorithm", failure.c_str());
        throw java::IllegalStateException(failure);
    }
    for ( int i = 0; i < numberOfBlocks; i++ ) {
        if ( outResults.get(i) == 0 ) {
            throw java::IllegalStateException(
                "Parallel hidden line rendering finished with pending blocks");
        }
    }
}
