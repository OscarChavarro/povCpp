#include <gtest/gtest.h>
#include "java/util/concurrent/locks/Condition.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

TEST(ReentrantLockTest, NewConditionSignalsUnderTheLock)
{
    // 1. Arrange
    java::ReentrantLock lock;
    java::Condition *condition = lock.newCondition();

    // Action
    lock.lock();
    condition->signalAll();
    condition->signal();
    lock.unlock();
    delete condition;

    // Assert
    SUCCEED();
}
