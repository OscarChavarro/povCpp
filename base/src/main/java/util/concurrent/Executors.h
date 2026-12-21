#ifndef __EXECUTORS__
#define __EXECUTORS__

#include "java/util/concurrent/ExecutorService.h"
#include "java/util/concurrent/ThreadFactory.h"

namespace java {

/**
Emulation of `java.util.concurrent.Executors`. The caller owns the executors.
*/
class Executors {
  public:
    static ExecutorService *newFixedThreadPool(int numberOfThreads);

    /**
    @param threadFactory makes the threads of the pool. It is only used during
    this call: unlike in Java, every thread starts with the pool
    */
    static ExecutorService *newFixedThreadPool(int numberOfThreads, ThreadFactory *threadFactory);
};

}

#endif
