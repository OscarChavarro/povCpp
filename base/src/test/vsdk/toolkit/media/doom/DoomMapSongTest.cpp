#include <gtest/gtest.h>

#include "vsdk/toolkit/media/doom/DoomMapSong.h"

TEST(DoomMapSongTest, GivesTheSongOfEachMapOfTheGames)
{
    EXPECT_STREQ("D_E1M5", DoomMapSong::lumpOf("E1M5").c_str());
    EXPECT_STREQ("D_E3M9", DoomMapSong::lumpOf("e3m9").c_str());
    EXPECT_STREQ("D_E3M4", DoomMapSong::lumpOf("E4M1").c_str());
    EXPECT_STREQ("D_E3M2", DoomMapSong::lumpOf("E4M2").c_str());
    EXPECT_STREQ("D_E1M9", DoomMapSong::lumpOf("E4M9").c_str());
    EXPECT_STREQ("D_RUNNIN", DoomMapSong::lumpOf("MAP01").c_str());
    EXPECT_STREQ("D_ULTIMA", DoomMapSong::lumpOf("MAP32").c_str());
}

TEST(DoomMapSongTest, GivesNothingForTheOtherNames)
{
    EXPECT_STREQ("", DoomMapSong::lumpOf("E5M1").c_str());
    EXPECT_STREQ("", DoomMapSong::lumpOf("E1M0").c_str());
    EXPECT_STREQ("", DoomMapSong::lumpOf("MAP00").c_str());
    EXPECT_STREQ("", DoomMapSong::lumpOf("MAP33").c_str());
    EXPECT_STREQ("", DoomMapSong::lumpOf("THINGS").c_str());
}
