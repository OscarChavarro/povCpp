#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "java/util/HashMap.h"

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

TEST(JavaHashMapTest, NewMapIsEmpty)
{
    java::HashMap<java::String, int> map;
    EXPECT_EQ(0, map.size());
    EXPECT_TRUE(map.isEmpty());
    EXPECT_EQ(nullptr, map.get(java::String("none")));
    EXPECT_FALSE(map.containsKey(java::String("none")));
}

TEST(JavaHashMapTest, PutGetReplaceAndRemove)
{
    java::HashMap<java::String, int> map;
    EXPECT_TRUE(map.put(java::String("one"), 1));
    EXPECT_TRUE(map.put(java::String("two"), 2));
    EXPECT_EQ(2, map.size());
    ASSERT_NE(nullptr, map.get(java::String("one")));
    EXPECT_EQ(1, *map.get(java::String("one")));

    EXPECT_TRUE(map.put(java::String("one"), 11));
    EXPECT_EQ(2, map.size());
    EXPECT_EQ(11, *map.get(java::String("one")));

    EXPECT_TRUE(map.remove(java::String("one")));
    EXPECT_FALSE(map.remove(java::String("one")));
    EXPECT_EQ(1, map.size());
    EXPECT_EQ(nullptr, map.get(java::String("one")));
    EXPECT_EQ(2, *map.get(java::String("two")));
}

TEST(JavaHashMapTest, GetGivesAWritableValue)
{
    java::HashMap<java::String, int> map;
    map.put(java::String("counter"), 0);
    int *value = map.get(java::String("counter"));
    ASSERT_NE(nullptr, value);
    *value = 5;
    EXPECT_EQ(5, *map.get(java::String("counter")));
}

TEST(JavaHashMapTest, EqualTextFromDistinctStringsFindsTheSameEntry)
{
    java::HashMap<java::String, int> map;
    char buffer[8] = {'v', 'e', 'r', 't', 'e', 'x', '\0', '\0'};
    map.put(java::String(buffer), 3);
    buffer[0] = 'V'; // The map keeps its own copy of the key
    EXPECT_EQ(nullptr, map.get(java::String(buffer)));
    ASSERT_NE(nullptr, map.get(java::String("vertex")));
    EXPECT_EQ(3, *map.get(java::String("vertex")));
}

TEST(JavaHashMapTest, ManyKeysSurviveRehashing)
{
    java::HashMap<java::String, int> map;
    for ( int i = 0; i < 5000; i++ ) {
        ASSERT_TRUE(map.put(keyFor(i), i));
    }
    EXPECT_EQ(5000, map.size());
    for ( int i = 0; i < 5000; i++ ) {
        const int *value = map.get(keyFor(i));
        ASSERT_NE(nullptr, value);
        EXPECT_EQ(i, *value);
    }
    for ( int i = 0; i < 5000; i += 2 ) {
        EXPECT_TRUE(map.remove(keyFor(i)));
    }
    EXPECT_EQ(2500, map.size());
    EXPECT_FALSE(map.containsKey(keyFor(10)));
    EXPECT_TRUE(map.containsKey(keyFor(11)));
}

TEST(JavaHashMapTest, ClearKeepsTheMapUsable)
{
    java::HashMap<java::String, int> map;
    map.put(java::String("a"), 1);
    map.clear();
    EXPECT_TRUE(map.isEmpty());
    EXPECT_EQ(nullptr, map.get(java::String("a")));
    EXPECT_TRUE(map.put(java::String("b"), 2));
    EXPECT_EQ(2, *map.get(java::String("b")));
}

TEST(JavaHashMapTest, CopiesAreIndependent)
{
    java::HashMap<java::String, int> original;
    for ( int i = 0; i < 100; i++ ) {
        original.put(keyFor(i), i);
    }
    java::HashMap<java::String, int> copy(original);
    java::HashMap<java::String, int> assigned;
    assigned.put(java::String("other"), -1);
    assigned = original;
    *copy.get(keyFor(1)) = 1000;
    assigned.remove(keyFor(2));
    EXPECT_EQ(1, *original.get(keyFor(1)));
    EXPECT_EQ(1000, *copy.get(keyFor(1)));
    EXPECT_TRUE(original.containsKey(keyFor(2)));
    EXPECT_FALSE(assigned.containsKey(java::String("other")));
    EXPECT_EQ(100, copy.size());
    EXPECT_EQ(99, assigned.size());
}

TEST(JavaHashMapTest, TryGetAndGetOrDefault)
{
    java::HashMap<java::String, int> map;
    map.put(java::String("present"), 9);
    EXPECT_TRUE(map.containsKey(java::String("present")));
    EXPECT_EQ(9, *map.get(java::String("present")));
    EXPECT_FALSE(map.containsKey(java::String("absent")));
    EXPECT_EQ(nullptr, map.get(java::String("absent")));
    EXPECT_EQ(9, map.getOrDefault(java::String("present"), -1));
    EXPECT_EQ(-1, map.getOrDefault(java::String("absent"), -1));
}

TEST(JavaHashMapTest, PointerValuesAreNotOwnedByTheMap)
{
    int first = 1;
    int second = 2;
    java::HashMap<java::String, int *> map;
    map.put(java::String("first"), &first);
    map.put(java::String("second"), &second);
    EXPECT_EQ(&first, *map.get(java::String("first")));
    map.clear(); // Clearing does not touch the pointed objects
    EXPECT_EQ(1, first);
    EXPECT_EQ(2, second);
}

TEST(JavaHashMapTest, CStringKeysCompareByAddress)
{
    // Documented behaviour: a `const char *` key is an identity key, as an
    // object reference is in Java; text keys must be java::String
    const char *storedName = "name";
    char sameText[5] = {'n', 'a', 'm', 'e', '\0'};
    java::HashMap<const char *, int> map;
    map.put(storedName, 1);
    EXPECT_NE(nullptr, map.get(storedName));
    EXPECT_EQ(nullptr, map.get(static_cast<const char *>(sameText)));
}
