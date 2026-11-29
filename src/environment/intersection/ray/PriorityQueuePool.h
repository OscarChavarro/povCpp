#ifndef __PRIORITY_QUEUE_POOL__
#define __PRIORITY_QUEUE_POOL__

#include "java/util/PriorityQueue.h"
#include "vsdk/toolkit/common/memoryManagement/MemoryPool.h"

template <class T>
class PriorityQueuePool {
  private:
    static constexpr int NUMBER_OF_PRIORITY_QUEUES = 32;
    // Initial capacity of each queue: a queue that needs more entries grows
    // (java::PriorityQueue::add), it never drops a candidate
    static constexpr int INITIAL_NUMBER_OF_ENTRIES = 128;

    MemoryPool<java::PriorityQueue<T>> storage;
    java::PriorityQueue<T> *queues;
    int nextFreeIndex[NUMBER_OF_PRIORITY_QUEUES];
    int headIndex;

  public:
    PriorityQueuePool();
    ~PriorityQueuePool();

    void init();
    java::PriorityQueue<T> *pop();
    void push(java::PriorityQueue<T> *queue);
};

#include "environment/intersection/ray/PriorityQueuePool.txx"

#endif
