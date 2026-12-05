#include "vsdk/toolkit/render/hiddenLine/ParallelHiddenLineTimings.h"

ParallelHiddenLineTimings::ParallelHiddenLineTimings()
{
    clear();
}

void ParallelHiddenLineTimings::clear()
{
    preparationNanoseconds = 0;
    transferNanoseconds = 0;
    edgeProcessingNanoseconds = 0;
    mergeNanoseconds = 0;
    freeLinesNanoseconds = 0;
    totalNanoseconds = 0;
    numberOfEdges = 0;
    numberOfBlocks = 0;
    numberOfWorkers = 0;
}

long long ParallelHiddenLineTimings::getPreparationNanoseconds() const
{
    return preparationNanoseconds;
}

void ParallelHiddenLineTimings::setPreparationNanoseconds(long long value)
{
    preparationNanoseconds = value;
}

long long ParallelHiddenLineTimings::getTransferNanoseconds() const
{
    return transferNanoseconds;
}

void ParallelHiddenLineTimings::setTransferNanoseconds(long long value)
{
    transferNanoseconds = value;
}

long long ParallelHiddenLineTimings::getEdgeProcessingNanoseconds() const
{
    return edgeProcessingNanoseconds;
}

void ParallelHiddenLineTimings::setEdgeProcessingNanoseconds(long long value)
{
    edgeProcessingNanoseconds = value;
}

long long ParallelHiddenLineTimings::getMergeNanoseconds() const
{
    return mergeNanoseconds;
}

void ParallelHiddenLineTimings::setMergeNanoseconds(long long value)
{
    mergeNanoseconds = value;
}

long long ParallelHiddenLineTimings::getFreeLinesNanoseconds() const
{
    return freeLinesNanoseconds;
}

void ParallelHiddenLineTimings::setFreeLinesNanoseconds(long long value)
{
    freeLinesNanoseconds = value;
}

long long ParallelHiddenLineTimings::getTotalNanoseconds() const
{
    return totalNanoseconds;
}

void ParallelHiddenLineTimings::setTotalNanoseconds(long long value)
{
    totalNanoseconds = value;
}

int ParallelHiddenLineTimings::getNumberOfEdges() const
{
    return numberOfEdges;
}

void ParallelHiddenLineTimings::setNumberOfEdges(int value)
{
    numberOfEdges = value;
}

int ParallelHiddenLineTimings::getNumberOfBlocks() const
{
    return numberOfBlocks;
}

void ParallelHiddenLineTimings::setNumberOfBlocks(int value)
{
    numberOfBlocks = value;
}

int ParallelHiddenLineTimings::getNumberOfWorkers() const
{
    return numberOfWorkers;
}

void ParallelHiddenLineTimings::setNumberOfWorkers(int value)
{
    numberOfWorkers = value;
}

java::String ParallelHiddenLineTimings::toString() const
{
    return java::String::format(
        "edges %d, blocks %d, workers %d: preparation %.3f ms, "
        "transfer %.3f ms, edges %.3f ms, merge %.3f ms, "
        "free lines %.3f ms, total %.3f ms",
        numberOfEdges, numberOfBlocks, numberOfWorkers,
        preparationNanoseconds / 1.0e6, transferNanoseconds / 1.0e6,
        edgeProcessingNanoseconds / 1.0e6, mergeNanoseconds / 1.0e6,
        freeLinesNanoseconds / 1.0e6, totalNanoseconds / 1.0e6);
}
