#include <cstring>
#include <gtest/gtest.h>
#include "java/io/BufferedReader.h"
#include "java/io/InputStream.h"
#include "java/io/InputStreamReader.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

namespace {

/** Gives its text in chunks of a fixed size, as a socket may do. */
class ChunkedInputStream : public java::InputStream {
    java::String text;
    size_t position;
    int chunk;

public:
    ChunkedInputStream(const java::String &text, int chunk)
        : text(text), position(0), chunk(chunk) {}

    int read() override
    {
        return position < static_cast<size_t>(text.length()) ?
            static_cast<unsigned char>(text.charAt(position++)) : -1;
    }

    int read(unsigned char *buffer, int offset, int length) override
    {
        if ( position >= static_cast<size_t>(text.length()) ) {
            return -1;
        }
        int n = static_cast<int>(text.length() - position);
        if ( n > length ) n = length;
        if ( n > chunk ) n = chunk;
        std::memcpy(buffer + offset, text.c_str() + position, n);
        position += n;
        return n;
    }

    void close() override {}
};

}

TEST(BufferedReaderTest, BufferedReaderReadsLinesOverChunks)
{
    // 1. Arrange
    ChunkedInputStream in("first line\r\nsecond\n\nlast\rafter", 3);
    java::InputStreamReader characters(in);
    java::BufferedReader reader(&characters);
    java::String line;

    // Action
    const bool lineRead1 = reader.readLine(line);

    // Assert
    ASSERT_TRUE(lineRead1);
    EXPECT_STREQ("first line", line.c_str());

    // Action
    const bool lineRead2 = reader.readLine(line);

    // Assert
    ASSERT_TRUE(lineRead2);
    EXPECT_STREQ("second", line.c_str());

    // Action
    const bool lineRead3 = reader.readLine(line);

    // Assert
    ASSERT_TRUE(lineRead3);
    EXPECT_STREQ("", line.c_str());

    // Action
    const bool lineRead4 = reader.readLine(line);

    // Assert
    ASSERT_TRUE(lineRead4);
    EXPECT_STREQ("last", line.c_str());

    // Action
    const bool lineRead5 = reader.readLine(line);

    // Assert
    ASSERT_TRUE(lineRead5);
    EXPECT_STREQ("after", line.c_str());

    // Action
    const bool lineRead6 = reader.readLine(line);

    // Assert
    EXPECT_FALSE(lineRead6);
}

TEST(BufferedReaderTest, BufferedReaderReadsCharacters)
{
    // 1. Arrange
    ChunkedInputStream in("one\r\ntwo\r\nthree", 4);
    java::InputStreamReader characters(in);
    java::BufferedReader reader(&characters);
    java::String line;
    char text[8];

    ASSERT_TRUE(reader.readLine(line));
    int count = 0;
    int n;

    // Action
    const int readValue1 = reader.read();
    const bool lineRead = reader.readLine(line);

    // Assert
    EXPECT_EQ('t', readValue1);
    ASSERT_TRUE(lineRead);
    EXPECT_STREQ("wo", line.c_str());

    // Action
    const int readValue2 = reader.read(text, 0, 0);
    while ( (n = reader.read(text, count, static_cast<int>(sizeof(text)) - count)) > 0 ) {
        count += n;
    }
    text[count] = '\0';
    const int readValue3 = reader.read();

    // Assert
    EXPECT_EQ(0, readValue2);
    EXPECT_STREQ("three", text);
    EXPECT_EQ(-1, readValue3);
}
