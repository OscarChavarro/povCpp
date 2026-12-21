#include <gtest/gtest.h>

#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "vsdk/toolkit/media/sound/BlockingSoundDevice.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

/**
A line that takes the samples without waiting, until it has some frames
*/
class CountingLine : public BlockingSoundDevice
{
  public:
    long long capacity;
    java::AtomicLong framesWritten;
    java::AtomicLong sum;
    bool waiting;
    bool closed;

    CountingLine(long long inCapacity, bool inWaiting)
        : capacity(inCapacity), framesWritten(0), sum(0), waiting(inWaiting), closed(false)
    {
    }

    ~CountingLine() override
    {
        close();
    }

  protected:
    bool waitsWhenFull() const override
    {
        return waiting;
    }

    bool openLine(int sampleRate, int, int framesPerPeriod) override
    {
        if (capacity == 0)
        {
            return false;
        }
        setFormat(sampleRate, 2, framesPerPeriod);
        return true;
    }

    bool writeToLine(const short *samples, int frames) override
    {
        for (int i = 0; i < 2 * frames; i++)
        {
            sum.addAndGet(samples[i]);
        }
        return framesWritten.addAndGet(frames) < capacity;
    }

    void closeLine() override
    {
        closed = true;
    }
};

class OnesSource : public SoundSource
{
  public:
    void fill(short *samples, int frames) override
    {
        for (int i = 0; i < 2 * frames; i++)
        {
            samples[i] = 1;
        }
    }
};

class LiveSource : public OnesSource
{
  public:
    bool isLive() const override
    {
        return true;
    }
};

/**
The thread of a `BlockingSoundDevice` over lines that take the samples without waiting.
*/
TEST(BlockingSoundDeviceTest, asksTheSourceAtTheSpeedOfTheClockUntilItIsClosed)
{
    OnesSource ones;
    CountingLine line(1000000000LL, false);

    const long long start = java::System::nanoTime();
    ASSERT_TRUE(line.open(1000, 1, 10, &ones));
    EXPECT_EQ(2, line.getChannels());
    for (int i = 0; i < 10000 && line.framesWritten.get() < 60; i++)
    {
        java::Thread::sleep(1);
    }
    line.close();
    const double elapsed = static_cast<double>(java::System::nanoTime() - start) / 1.0e9;

    const long long written = line.framesWritten.get();
    EXPECT_GE(written, 60);
    EXPECT_LE(static_cast<double>(written), elapsed * 1000.0 + 3 * 10);
    EXPECT_EQ(2 * written, line.sum.get());
    EXPECT_FALSE(line.isOpen());
    EXPECT_TRUE(line.closed);
    java::Thread::sleep(30);
    EXPECT_EQ(written, line.framesWritten.get());
}

TEST(BlockingSoundDeviceTest, givesWithoutAPauseWhatALineTakesWhenItStarts)
{
    OnesSource ones;
    CountingLine line(1000000000LL, true);

    const long long start = java::System::nanoTime();
    ASSERT_TRUE(line.open(1000, 1, 10, &ones));
    for (int i = 0; i < 10000 && line.framesWritten.get() < 1000; i++)
    {
        java::Thread::sleep(1);
    }
    line.close();
    const double elapsed = static_cast<double>(java::System::nanoTime() - start) / 1.0e9;

    const double written = static_cast<double>(line.framesWritten.get());
    EXPECT_GT(written, elapsed * 1000.0 + 3 * 10);
    EXPECT_LE(written, elapsed * 1000.0 + 1000.0 + 3 * 10);
}

/**
The sounds of a game: what the line would take before it waits is not given,
because it would be heard later
*/
TEST(BlockingSoundDeviceTest, asksALiveSourceAsLateAsItCan)
{
    LiveSource live;
    CountingLine line(1000000000LL, true);

    const long long start = java::System::nanoTime();
    ASSERT_TRUE(line.open(1000, 1, 10, &live));
    for (int i = 0; i < 10000 && line.framesWritten.get() < 60; i++)
    {
        java::Thread::sleep(1);
    }
    line.close();
    const double elapsed = static_cast<double>(java::System::nanoTime() - start) / 1.0e9;

    EXPECT_LE(static_cast<double>(line.framesWritten.get()), elapsed * 1000.0 + 3 * 10);
}

TEST(BlockingSoundDeviceTest, isNotOpenWhenTheLineFails)
{
    OnesSource ones;
    CountingLine failing(20, false);
    CountingLine missing(0, false);

    ASSERT_TRUE(failing.open(1000, 1, 10, &ones));
    for (int i = 0; i < 10000 && failing.isOpen(); i++)
    {
        java::Thread::sleep(1);
    }
    EXPECT_FALSE(failing.isOpen());
    failing.close();
    EXPECT_TRUE(failing.closed);
    EXPECT_FALSE(missing.open(1000, 1, 10, &ones));
    missing.close();
    EXPECT_FALSE(missing.closed);
}
