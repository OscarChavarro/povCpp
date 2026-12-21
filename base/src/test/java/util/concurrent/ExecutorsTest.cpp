#include <gtest/gtest.h>
#include "java/lang/Throwable.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/Executors.h"

/**
Gives the double of a number; a negative one is an error, which is not an
`Exception`, as `java.lang.Error`.
*/
class ExecutorsTestTask : public java::Callable<int> {
  private:
    const int number;

  public:
    explicit ExecutorsTestTask(int inNumber) : number(inNumber) {}

    virtual int call()
    {
        if ( number < 0 ) {
            throw java::Throwable("negative number");
        }
        return 2 * number;
    }
};

class ExecutorsTestThreadFactory : public java::ThreadFactory {
  private:
    int count;

  public:
    ExecutorsTestThreadFactory() : count(0) {}

    int getCount() const { return count; }

    virtual java::Thread *newThread(java::Runnable *task)
    {
        count++;
        return new java::Thread(nullptr, task, "test", 1024 * 1024);
    }
};

TEST(ExecutorsTest, EveryTaskGivesItsResult)
{
    // 1. Arrange
    java::ExecutorService *executor = java::Executors::newFixedThreadPool(4);
    java::ArrayList<java::Future<int> > futures;

    // Action
    for ( int i = 0; i < 100; i++ ) {
        futures.add(executor->submit(new ExecutorsTestTask(i)));
    }

    // Assert
    for ( int j = 0; j < 100; j++ ) {
        EXPECT_EQ(2 * j, futures.get(j).get());
    }

    delete executor;
}

TEST(ExecutorsTest, TheFailureOfATaskIsThrownByItsFuture)
{
    // 1. Arrange
    java::ExecutorService *executor = java::Executors::newFixedThreadPool(2);
    java::String message;

    // Action
    java::Future<int> failed = executor->submit(new ExecutorsTestTask(-1));
    java::Future<int> next = executor->submit(new ExecutorsTestTask(3));
    try {
        failed.get();
    }
    catch ( const java::ExecutionException &e ) {
        message = e.getMessage();
    }

    // Assert
    EXPECT_STREQ("negative number", message.c_str());
    EXPECT_EQ(6, next.get());

    delete executor;
}

TEST(ExecutorsTest, TheFactoryMakesTheThreads)
{
    // 1. Arrange
    ExecutorsTestThreadFactory factory;

    // Action
    java::ExecutorService *executor = java::Executors::newFixedThreadPool(3, &factory);
    const int result = executor->submit(new ExecutorsTestTask(21)).get();

    // Assert
#ifdef VITRAL_WITH_POSIX_THREADS
    EXPECT_EQ(3, factory.getCount());
#endif
    EXPECT_EQ(42, result);

    // Action
    executor->shutdownNow();

    // Assert
    EXPECT_THROW(executor->submit(new ExecutorsTestTask(1)).get(), java::ExecutionException);

    delete executor;
}
