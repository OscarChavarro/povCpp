#include <gtest/gtest.h>
#include "java/io/OutputStream.h"
#include "java/io/PrintWriter.h"
#include "java/lang/RuntimeException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

namespace {

class StringOutputStream : public java::OutputStream {
public:
    java::String text;
    bool failing = false;
    int flushes = 0;

    void write(int value) override
    {
        if ( failing ) throw java::RuntimeException("closed");
        text += static_cast<char>(value);
    }

    void write(const unsigned char *buffer, int offset, int length) override
    {
        if ( failing ) throw java::RuntimeException("closed");
        for ( int i = 0; i < length; i++ ) {
            text += static_cast<char>(buffer[offset + i]);
        }
    }

    void flush() override { flushes++; }
    void close() override {}
};

}

TEST(PrintWriterTest, PrintWriterFlushesAndReportsErrors)
{
    // 1. Arrange
    StringOutputStream out;
    java::PrintWriter writer(&out, true);

    // Action
    writer.println("{\"id\":1}");

    // Assert
    EXPECT_STREQ("{\"id\":1}\n", out.text.c_str());
    EXPECT_EQ(1, out.flushes);

    // Action
    const bool hasError1 = writer.checkError();
    out.failing = true;
    writer.println("lost");
    const bool hasError2 = writer.checkError();

    // Assert
    EXPECT_FALSE(hasError1);
    EXPECT_TRUE(hasError2);
}
