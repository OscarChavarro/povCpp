#ifndef __PARALLEL_HIDDEN_LINE_TIMINGS__
#define __PARALLEL_HIDDEN_LINE_TIMINGS__

#include "java/lang/String.h"

/**
Elapsed times and work sizes of the last call of a
`ParallelHiddenLineRenderer`, for measuring where the time of a rendering
goes. Times are in nanoseconds of the clock of the platform.
C++ counterpart of Java's `vsdk.toolkit.render.hiddenLine.ParallelHiddenLineTimings`.
*/
class ParallelHiddenLineTimings {
private:
    long long preparationNanoseconds;
    long long transferNanoseconds;
    long long edgeProcessingNanoseconds;
    long long mergeNanoseconds;
    long long freeLinesNanoseconds;
    long long totalNanoseconds;
    int numberOfEdges;
    int numberOfBlocks;
    int numberOfWorkers;

public:
    ParallelHiddenLineTimings();

    void clear();

    /**
    @return time to build the edge and contour caches and the
    visibility-query caches of the solids
    */
    long long getPreparationNanoseconds() const;
    void setPreparationNanoseconds(long long value);

    /**
    @return time to start the workers and give them the scene (only where
    workers do not share the memory of the caller, as TypeScript ones; 0
    otherwise)
    */
    long long getTransferNanoseconds() const;
    void setTransferNanoseconds(long long value);

    /** @return time from the first block taken to the last one finished */
    long long getEdgeProcessingNanoseconds() const;
    void setEdgeProcessingNanoseconds(long long value);

    /** @return time to append the results of the blocks, in order */
    long long getMergeNanoseconds() const;
    void setMergeNanoseconds(long long value);

    /** @return time to process the free lines (0 without them) */
    long long getFreeLinesNanoseconds() const;
    void setFreeLinesNanoseconds(long long value);

    /** @return time of the whole call */
    long long getTotalNanoseconds() const;
    void setTotalNanoseconds(long long value);

    /** @return edges of the solids processed */
    int getNumberOfEdges() const;
    void setNumberOfEdges(int value);

    /** @return blocks the edges were divided in (0: processed by the caller) */
    int getNumberOfBlocks() const;
    void setNumberOfBlocks(int value);

    /** @return workers that processed blocks (0: processed by the caller) */
    int getNumberOfWorkers() const;
    void setNumberOfWorkers(int value);

    java::String toString() const;
};

#endif
