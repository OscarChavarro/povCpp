#include "vsdk/toolkit/render/stereo/StereoWiggleSchedule.h"

constexpr int StereoWiggleSchedule::LEFT_CHANNEL;
constexpr int StereoWiggleSchedule::RIGHT_CHANNEL;

StereoWiggleSchedule::StereoWiggleSchedule(double timeLimit) :
    clock(),
    timeLimit(timeLimit),
    channelToShow(LEFT_CHANNEL),
    inFrame(false)
{
    clock.start();
}

double StereoWiggleSchedule::getTimeLimit() const
{
    return timeLimit;
}

int StereoWiggleSchedule::getChannelToShow() const
{
    return channelToShow;
}

bool StereoWiggleSchedule::isInFrame() const
{
    return inFrame;
}

void StereoWiggleSchedule::beginFrame()
{
    inFrame = true;
}

void StereoWiggleSchedule::endFrame()
{
    inFrame = false;
}

bool StereoWiggleSchedule::showChannel(int channel)
{
    if ( !inFrame || channelToShow != channel ) {
        return false;
    }
    inFrame = false;
    checkTime();
    return true;
}

void StereoWiggleSchedule::checkTime()
{
    clock.stop();
    if ( clock.getElapsedRealTime() > timeLimit ) {
        clock.start();
        channelToShow = channelToShow == LEFT_CHANNEL ? RIGHT_CHANNEL :
            LEFT_CHANNEL;
    }
}
