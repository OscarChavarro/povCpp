#ifndef __STEREO_WIGGLE_SCHEDULE__
#define __STEREO_WIGGLE_SCHEDULE__

#include "vsdk/toolkit/processing/StopWatch.h"

/**
Schedule of the wiggle stereo strategy: each frame shows only one channel,
and the channel shown alternates (1, 2, 1...) once more than `timeLimit`
seconds have passed since the last change.

C++ counterpart of Java's `vsdk.toolkit.render.stereo.StereoWiggleSchedule`.
*/
class StereoWiggleSchedule {
public:
    static constexpr int LEFT_CHANNEL = 1;
    static constexpr int RIGHT_CHANNEL = 2;

    /**
    @param timeLimit seconds each channel is shown
    */
    explicit StereoWiggleSchedule(double timeLimit);

    double getTimeLimit() const;

    int getChannelToShow() const;

    bool isInFrame() const;

    /** Starts a frame: one channel may be shown */
    void beginFrame();

    /** Ends a frame */
    void endFrame();

    /**
    @param channel `LEFT_CHANNEL` or `RIGHT_CHANNEL`
    @return true if the channel is drawn in the current frame; then the frame
    shows no other channel, and the channel to show alternates if its time is
    over
    */
    bool showChannel(int channel);

private:
    StopWatch clock;
    double timeLimit;
    int channelToShow;
    bool inFrame;

    void checkTime();
};

#endif
