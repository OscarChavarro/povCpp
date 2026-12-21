#include <gtest/gtest.h>
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/atomic/AtomicLong.h"

namespace {

class Counter : public java::Runnable {
public:
    java::AtomicLong runs;
    void run() override { runs.incrementAndGet(); }
};

}

TEST(ThreadTest, ThreadRunsItsTarget)
{
    // 1. Arrange
    Counter counter;
    java::Thread thread(&counter);

    thread.setName("counter");

    // Action
    thread.start();
    thread.join();

    // Assert
    EXPECT_EQ(1, counter.runs.get());
    EXPECT_STREQ("counter", thread.getName().c_str());
}

TEST(ThreadTest, ThreadMayDestroyItsOwnObject)
{
    // 1. Arrange
    struct SelfDeleting : public java::Runnable {
        java::Thread *thread = nullptr;
        java::AtomicLong *done = nullptr;
        void run() override
        {
            delete thread;
            done->set(1);
            delete this;
        }
    };
    java::AtomicLong done;
    SelfDeleting *task = new SelfDeleting();
    task->done = &done;
    task->thread = new java::Thread(task);
    java::Thread *thread = task->thread;

    // Action
    thread->start();
    for ( int i = 0; i < 200 && done.get() == 0; i++ ) {
        java::Thread::sleep(5);
    }

    // Assert
    EXPECT_EQ(1, done.get());
}

TEST(ThreadTest, ThreadHasTheStackThatWasAsked)
{
    // 1. Arrange
    struct StackUser : public java::Runnable {
        java::AtomicLong sum;
        void run() override
        {
            // The default stack of the system has 8 MB
            volatile unsigned char room[24 * 1024 * 1024];
            for ( size_t i = 0; i < sizeof(room); i += 4096 ) {
                room[i] = 1;
                sum.set(sum.get() + room[i]);
            }
        }
    };
    StackUser user;
    java::Thread thread(nullptr, &user, "stack", 32 * 1024 * 1024);

    // Action
    thread.start();
    thread.join();

    // Assert
    EXPECT_EQ(24 * 256, user.sum.get());
    EXPECT_STREQ("stack", thread.getName().c_str());
}
