#include "java/util/ArrayDeque.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/Executors.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

namespace java {

namespace {

class DefaultThreadFactory : public ThreadFactory {
  public:
    virtual Thread *newThread(Runnable *task)
    {
        return new Thread(task);
    }
};

}

/**
The executor of `Executors::newFixedThreadPool`. Its threads run the executor
itself, whose `run` takes the tasks of the queue until the shutdown.

Without POSIX threads (`VITRAL_WITH_POSIX_THREADS`), each task runs when it is
submitted, in the thread of the caller.
*/
class FixedThreadPoolExecutor : public ExecutorService, public Runnable {
  private:
    ReentrantLock lock;
    // There is a task in the queue, or the threads have to end
    Condition *workAvailable;
    ArrayDeque<TaskBase *> tasks;
    ArrayList<Thread *> workers;
    bool stopped;

    FixedThreadPoolExecutor(const FixedThreadPoolExecutor &other);
    FixedThreadPoolExecutor &operator=(const FixedThreadPoolExecutor &other);

  public:
    FixedThreadPoolExecutor(int numberOfThreads, ThreadFactory *threadFactory)
        : workAvailable(lock.newCondition()), tasks(), workers(), stopped(false)
    {
#ifdef VITRAL_WITH_POSIX_THREADS
        const int count = numberOfThreads < 1 ? 1 : numberOfThreads;
        for ( int i = 0; i < count; i++ ) {
            workers.add(threadFactory->newThread(this));
        }
        for ( long int j = 0; j < workers.size(); j++ ) {
            workers.get(j)->start();
        }
#else
        (void)numberOfThreads;
        (void)threadFactory;
#endif
    }

    virtual ~FixedThreadPoolExecutor()
    {
        shutdownNow();
        delete workAvailable;
    }

    /**
    Body of the threads of the pool.
    */
    virtual void run()
    {
        while ( true ) {
            lock.lock();
            while ( tasks.isEmpty() && !stopped ) {
                workAvailable->await();
            }
            if ( tasks.isEmpty() ) {
                lock.unlock();
                return;
            }
            TaskBase *task = tasks.peekFirst();
            tasks.removeFirst();
            lock.unlock();

            task->run();
            delete task;
        }
    }

    virtual void shutdownNow()
    {
        lock.lock();
        const bool first = !stopped;
        stopped = true;
        workAvailable->signalAll();
        lock.unlock();
        if ( !first ) {
            return;
        }

        for ( long int i = 0; i < workers.size(); i++ ) {
            workers.get(i)->join();
            delete workers.get(i);
        }
        workers.clear();
    }

  protected:
    virtual bool enqueue(TaskBase *task)
    {
        lock.lock();
        if ( stopped ) {
            lock.unlock();
            return false;
        }
#ifdef VITRAL_WITH_POSIX_THREADS
        tasks.addLast(task);
        lock.unlock();
        // Out of the lock, so that the thread that wakes up finds it free
        workAvailable->signal();
#else
        lock.unlock();
        task->run();
        delete task;
#endif
        return true;
    }
};

ExecutorService *
Executors::newFixedThreadPool(int numberOfThreads)
{
    DefaultThreadFactory threadFactory;
    return newFixedThreadPool(numberOfThreads, &threadFactory);
}

ExecutorService *
Executors::newFixedThreadPool(int numberOfThreads, ThreadFactory *threadFactory)
{
    return new FixedThreadPoolExecutor(numberOfThreads, threadFactory);
}

}
