#include <gtest/gtest.h>
#include <set>

#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.h"

/*
C++ counterpart of Java's `DoomMapThingTypeTest`: the types of the things of
DOOM and DOOM II by the numbers of the THINGS lump.
*/
TEST(DoomMapThingTypeTest, given_numbersOfTheThingsLump_when_typed_then_theTypeAndItsCategory)
{
    // Arrange
    const int count = 9;
    const int numbers[count] = {1, 11, 14, 3001, 2035, 2012, 13, 34, 89};

    // Action
    DoomMapThingType types[count];
    for ( int i = 0; i < count; i++ ) {
        types[i] = DoomMapThingTypeUtil::of(numbers[i]);
    }

    // Assert
    const DoomMapThingType expected[count] = {
        DoomMapThingType::PLAYER_1_START, DoomMapThingType::DEATHMATCH_START,
        DoomMapThingType::TELEPORT_DESTINATION, DoomMapThingType::IMP, DoomMapThingType::BARREL,
        DoomMapThingType::MEDIKIT, DoomMapThingType::RED_KEYCARD, DoomMapThingType::CANDLE,
        DoomMapThingType::MONSTER_SPAWNER
    };
    for ( int i = 0; i < count; i++ ) {
        EXPECT_EQ(expected[i], types[i]) << "type " << i;
    }
    EXPECT_EQ(DoomMapThingCategory::PLAYER_START, DoomMapThingTypeUtil::getCategory(types[0]));
    EXPECT_EQ(DoomMapThingCategory::MONSTER, DoomMapThingTypeUtil::getCategory(types[3]));
    EXPECT_EQ(DoomMapThingCategory::OBSTACLE, DoomMapThingTypeUtil::getCategory(types[4]));
    EXPECT_EQ(DoomMapThingCategory::HEALTH, DoomMapThingTypeUtil::getCategory(types[5]));
    EXPECT_EQ(DoomMapThingCategory::KEY, DoomMapThingTypeUtil::getCategory(types[6]));
    EXPECT_EQ(DoomMapThingCategory::DECORATION, DoomMapThingTypeUtil::getCategory(types[7]));
    EXPECT_EQ(DoomMapThingCategory::GAME_CONTROL, DoomMapThingTypeUtil::getCategory(types[8]));
    EXPECT_EQ(3001, DoomMapThingTypeUtil::getDoomEdNum(DoomMapThingType::IMP));
}

TEST(DoomMapThingTypeTest, given_numbersOfNoThingOfDoom_when_typed_then_unknown)
{
    // Arrange
    DoomMapThing heretic(Vector2Di(0, 0), 0, 7001, 7);

    // Action
    DoomMapThingType type = heretic.getThingType();

    // Assert
    EXPECT_EQ(DoomMapThingType::UNKNOWN, type);
    EXPECT_EQ(DoomMapThingType::UNKNOWN, DoomMapThingTypeUtil::of(-1));
    EXPECT_EQ(DoomMapThingType::UNKNOWN, DoomMapThingTypeUtil::of(0));
    EXPECT_EQ(7001, heretic.getType());
}

TEST(DoomMapThingTypeTest, given_allTheTypes_when_numbered_then_noNumberIsRepeated)
{
    // Arrange
    const DoomMapThingType* types = DoomMapThingTypeUtil::values();

    // Action
    std::set<int> numbers;
    for ( int i = 0; i < DoomMapThingTypeUtil::COUNT; i++ ) {
        numbers.insert(DoomMapThingTypeUtil::getDoomEdNum(types[i]));
    }

    // Assert
    EXPECT_EQ(124, DoomMapThingTypeUtil::COUNT);
    EXPECT_EQ(124u, numbers.size());
    EXPECT_EQ(DoomMapThingType::UNKNOWN, types[DoomMapThingTypeUtil::COUNT - 1]);
    EXPECT_STREQ("IMP", DoomMapThingTypeUtil::name(DoomMapThingType::IMP));
}
