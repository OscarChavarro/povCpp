#include "vsdk/toolkit/media/music/synthesis/PlayedVoice.h"

PlayedVoice::PlayedVoice() : released(true), channel(0), key(0), velocity(0), order(0), second(false)
{
}

PlayedVoice::~PlayedVoice()
{
}

void PlayedVoice::take(int inChannel, int inKey, int inVelocity, int inOrder, bool inSecond)
{
    released = false;
    channel = inChannel;
    key = inKey;
    velocity = inVelocity;
    order = inOrder;
    second = inSecond;
}

void PlayedVoice::release()
{
    released = true;
    releaseSound();
}
