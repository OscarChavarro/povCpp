#include "vsdk/toolkit/media/doom/DoomMapSong.h"

namespace
{

const char *const PREFIX = "D_";
constexpr char REPEATED_EPISODE = '4';
constexpr int SONG_COUNT = 32;
const char *const SONGS_OF_THE_REPEATED_EPISODE[] = {"E3M4", "E3M2", "E3M3", "E1M5", "E2M7",
                                                     "E2M4", "E2M6", "E2M5", "E1M9"};
const char *const SONGS_WITHOUT_EPISODES[SONG_COUNT] = {
    "RUNNIN", "STALKS", "COUNTD", "BETWEE", "DOOM",   "THE_DA", "SHAWN",  "DDTBLU", "IN_CIT", "DEAD",   "STLKS2",
    "THEDA2", "DOOM2",  "DDTBL2", "RUNNI2", "DEAD2",  "STLKS3", "ROMERO", "SHAWN2", "MESSAG", "COUNT2", "DDTBL3",
    "AMPIE",  "THEDA3", "ADRIAN", "MESSG2", "ROMER2", "TENSE",  "SHAWN3", "OPENIN", "EVIL",   "ULTIMA"};

} // namespace

bool DoomMapSong::isDigit(char c, char first, char last)
{
    return c >= first && c <= last;
}

java::String DoomMapSong::lumpOf(const java::String &mapName)
{
    const java::String name = mapName.toUpperCase();
    if (name.length() == 4 && name.charAt(0) == 'E' && isDigit(name.charAt(1), '1', '4') && name.charAt(2) == 'M' &&
        isDigit(name.charAt(3), '1', '9'))
    {
        const int map = name.charAt(3) - '1';
        return PREFIX +
               (name.charAt(1) == REPEATED_EPISODE ? java::String(SONGS_OF_THE_REPEATED_EPISODE[map]) : name);
    }
    if (name.length() == 5 && name.startsWith("MAP") && isDigit(name.charAt(3), '0', '9') &&
        isDigit(name.charAt(4), '0', '9'))
    {
        const int map = 10 * (name.charAt(3) - '0') + (name.charAt(4) - '0') - 1;
        return map < 0 || map >= SONG_COUNT ? java::String() : PREFIX + java::String(SONGS_WITHOUT_EPISODES[map]);
    }
    return java::String();
}
