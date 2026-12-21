#include <cmath>

#include "vsdk/toolkit/media/music/MidiAccompaniment.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiPlayerState.h"

MidiAccompaniment::MidiAccompaniment(MidiPlayer *inPlayer) : player(inPlayer), going(false)
{
}

MidiAccompaniment::~MidiAccompaniment()
{
    player->stop();
    delete player;
}

void MidiAccompaniment::follow(double seconds)
{
    if (player->getDuration() <= 0.0)
    {
        return;
    }
    if (!going)
    {
        going = true;
        player->seek(std::fmod(seconds, player->getDuration()));
        player->play();
    }
    else if (player->getState() == MidiPlayerState::PLAYING && player->getPosition() >= player->getDuration())
    {
        player->seek(0.0);
    }
}

void MidiAccompaniment::pause()
{
    going = false;
    player->pause();
}

void MidiAccompaniment::dispose()
{
    going = false;
    player->dispose();
}
