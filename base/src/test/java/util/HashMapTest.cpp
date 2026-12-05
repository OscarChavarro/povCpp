#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
#include "java/util/PriorityQueue.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"

/*
Contract tests for `java::HashMap`, the C++ emulation of
`java.util.HashMap`, with the `java::String` keys used by the readers:
insertion, replacement, removal, growth, copies, and the identity semantics
of raw C string keys (which compare by address, so names must be stored as
`java::String`).
*/

namespace {

java::String keyFor(int i)
{
    return java::String("key") + java::String::valueOf(i);
}

}

TEST(HashMapTest, StringKeysAreComparedWithEquals)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;
    java::String key("key");

    // Action
    map.put(key, 7);

    // Assert
    EXPECT_TRUE(map.containsKey(java::String("key")));
    EXPECT_EQ(7, *map.get(java::String("key")));
}

TEST(HashMapTest, NewMapIsEmpty)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;

    // Action
    const long size = map.size();
    const bool isEmpty = map.isEmpty();
    int* value = map.get(java::String("none"));

    // Assert
    EXPECT_EQ(0, size);
    EXPECT_TRUE(isEmpty);
    EXPECT_EQ(nullptr, value);

    // Action
    const bool containsKey = map.containsKey(java::String("none"));

    // Assert
    EXPECT_FALSE(containsKey);
}

TEST(HashMapTest, PutGetReplaceAndRemove)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;

    // Action
    const bool previousValue1 = map.put(java::String("one"), 1);

    // Assert
    EXPECT_TRUE(previousValue1);

    // Action
    const bool previousValue2 = map.put(java::String("two"), 2);

    // Assert
    EXPECT_TRUE(previousValue2);
    EXPECT_EQ(2, map.size());
    ASSERT_NE(nullptr, map.get(java::String("one")));
    EXPECT_EQ(1, *map.get(java::String("one")));

    // Action
    const bool previousValue3 = map.put(java::String("one"), 11);

    // Assert
    EXPECT_TRUE(previousValue3);
    EXPECT_EQ(2, map.size());
    EXPECT_EQ(11, *map.get(java::String("one")));

    // Action
    const bool removed1 = map.remove(java::String("one"));

    // Assert
    EXPECT_TRUE(removed1);

    // Action
    const bool removed2 = map.remove(java::String("one"));

    // Assert
    EXPECT_FALSE(removed2);
    EXPECT_EQ(1, map.size());
    EXPECT_EQ(nullptr, map.get(java::String("one")));
    EXPECT_EQ(2, *map.get(java::String("two")));
}

TEST(HashMapTest, GetGivesAWritableValue)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;
    map.put(java::String("counter"), 0);

    // Action
    int *value = map.get(java::String("counter"));

    // Assert
    ASSERT_NE(nullptr, value);

    // Action
    *value = 5;

    // Assert
    EXPECT_EQ(5, *map.get(java::String("counter")));
}

TEST(HashMapTest, EqualTextFromDistinctStringsFindsTheSameEntry)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;
    char buffer[8] = {'v', 'e', 'r', 't', 'e', 'x', '\0', '\0'};

    // Action
    map.put(java::String(buffer), 3);
    buffer[0] = 'V'; // The map keeps its own copy of the key

    // Assert
    EXPECT_EQ(nullptr, map.get(java::String(buffer)));
    ASSERT_NE(nullptr, map.get(java::String("vertex")));
    EXPECT_EQ(3, *map.get(java::String("vertex")));
}

TEST(HashMapTest, ManyKeysSurviveRehashing)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;

    // Action / Assert
    for ( int i = 0; i < 5000; i++ ) {
        ASSERT_TRUE(map.put(keyFor(i), i));
    }

    // Assert
    EXPECT_EQ(5000, map.size());
    for ( int i = 0; i < 5000; i++ ) {
        const int *value = map.get(keyFor(i));
        ASSERT_NE(nullptr, value);
        EXPECT_EQ(i, *value);
    }

    // Action / Assert
    for ( int i = 0; i < 5000; i += 2 ) {
        EXPECT_TRUE(map.remove(keyFor(i)));
    }

    // Assert
    EXPECT_EQ(2500, map.size());
    EXPECT_FALSE(map.containsKey(keyFor(10)));
    EXPECT_TRUE(map.containsKey(keyFor(11)));
}

TEST(HashMapTest, ClearKeepsTheMapUsable)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;
    map.put(java::String("a"), 1);

    // Action
    map.clear();

    // Assert
    EXPECT_TRUE(map.isEmpty());
    EXPECT_EQ(nullptr, map.get(java::String("a")));

    // Action
    const bool previousValue = map.put(java::String("b"), 2);

    // Assert
    EXPECT_TRUE(previousValue);
    EXPECT_EQ(2, *map.get(java::String("b")));
}

TEST(HashMapTest, CopiesAreIndependent)
{
    // 1. Arrange
    java::HashMap<java::String, int> original;
    for ( int i = 0; i < 100; i++ ) {
        original.put(keyFor(i), i);
    }
    java::HashMap<java::String, int> copy(original);
    java::HashMap<java::String, int> assigned;
    assigned.put(java::String("other"), -1);
    assigned = original;
    *copy.get(keyFor(1)) = 1000;

    // Action
    assigned.remove(keyFor(2));

    // Assert
    EXPECT_EQ(1, *original.get(keyFor(1)));
    EXPECT_EQ(1000, *copy.get(keyFor(1)));
    EXPECT_TRUE(original.containsKey(keyFor(2)));
    EXPECT_FALSE(assigned.containsKey(java::String("other")));
    EXPECT_EQ(100, copy.size());
    EXPECT_EQ(99, assigned.size());
}

TEST(HashMapTest, TryGetAndGetOrDefault)
{
    // 1. Arrange
    java::HashMap<java::String, int> map;

    // Action
    map.put(java::String("present"), 9);

    // Assert
    EXPECT_TRUE(map.containsKey(java::String("present")));
    EXPECT_EQ(9, *map.get(java::String("present")));
    EXPECT_FALSE(map.containsKey(java::String("absent")));
    EXPECT_EQ(nullptr, map.get(java::String("absent")));
    EXPECT_EQ(9, map.getOrDefault(java::String("present"), -1));
    EXPECT_EQ(-1, map.getOrDefault(java::String("absent"), -1));
}

TEST(HashMapTest, PointerValuesAreNotOwnedByTheMap)
{
    // 1. Arrange
    int first = 1;
    int second = 2;
    java::HashMap<java::String, int *> map;

    // Action
    map.put(java::String("first"), &first);
    map.put(java::String("second"), &second);

    // Assert
    EXPECT_EQ(&first, *map.get(java::String("first")));

    // Action
    map.clear(); // Clearing does not touch the pointed objects

    // Assert
    EXPECT_EQ(1, first);
    EXPECT_EQ(2, second);
}

TEST(HashMapTest, CStringKeysCompareByAddress)
{
    // 1. Arrange
    // Documented behaviour: a `const char *` key is an identity key, as an
    // object reference is in Java; text keys must be java::String
    const char *storedName = "name";
    char sameText[5] = {'n', 'a', 'm', 'e', '\0'};
    java::HashMap<const char *, int> map;

    // Action
    map.put(storedName, 1);

    // Assert
    EXPECT_NE(nullptr, map.get(storedName));
    EXPECT_EQ(nullptr, map.get(static_cast<const char *>(sameText)));
}
