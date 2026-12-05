#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/io/IOException.h"
#include "java/io/PrintStream.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/Formatter.h"
#include "java/util/FormatterClosedException.h"

// The expected values are the ones of the JDK 17.

namespace {

class LogStream : public java::OutputStream {
  public:
    java::StringBuilder text;
    int flushes;
    int closes;

    LogStream() : text(), flushes(0), closes(0) {}
    void write(int value) override { text.append(static_cast<char>(value)); }
    void write(const unsigned char *buffer, int offset, int length) override {
        text.append(reinterpret_cast<const char *>(buffer), offset, length);
    }
    void flush() override { flushes++; }
    void close() override { closes++; }
};

class FailingAppendable : public java::Appendable {
  public:
    FailingAppendable &append(const java::String &) override { throw java::IOException("bad"); }
    FailingAppendable &append(const java::String &, int, int) override { throw java::IOException("bad"); }
    FailingAppendable &append(char) override { throw java::IOException("bad"); }
};

}

TEST(FormatterTest, ownStringBuilder) {
    // 1. Arrange
    java::Formatter f;
    java::Formatter g(static_cast<java::Appendable *>(nullptr));

    // Action
    const java::Formatter& formatted = f.format("%d-%s", 1, "a").format("!");
    const java::StringBuilder *out = dynamic_cast<const java::StringBuilder *>(f.out());
    java::Appendable* out2 = g.out();

    // Assert
    EXPECT_EQ(&f, &formatted);
    ASSERT_NE(nullptr, out);
    EXPECT_STREQ("1-a!", out->toString().c_str());
    EXPECT_STREQ("1-a!", f.toString().c_str());

    // Action
    f.flush();
    const java::IOException* ioException = f.ioException();

    // Assert
    EXPECT_EQ(nullptr, ioException);
    EXPECT_NE(nullptr, dynamic_cast<java::StringBuilder *>(out2));
}

TEST(FormatterTest, closed) {
    // 1. Arrange
    java::Formatter f;

    // Action
    f.close();
    f.close();

    // Action / Assert
    EXPECT_THROW(f.out(), java::FormatterClosedException);
    EXPECT_THROW(f.toString(), java::FormatterClosedException);
    EXPECT_THROW(f.flush(), java::FormatterClosedException);
    EXPECT_THROW(f.format("x"), java::IllegalStateException);

    // Action
    const java::IOException* ioException = f.ioException();

    // Assert
    EXPECT_EQ(nullptr, ioException);
}

TEST(FormatterTest, givenStringBuilder) {
    // 1. Arrange
    java::StringBuilder sb("p");
    java::Formatter f(&sb);

    // Action
    f.format("%d", 5);
    java::Appendable* out = f.out();

    // Assert
    EXPECT_EQ(&sb, out);
    EXPECT_STREQ("p5", f.toString().c_str());

    // Action
    f.close();

    // Assert
    EXPECT_STREQ("p5", sb.toString().c_str());
}

TEST(FormatterTest, outputStreamIsBuffered) {
    // 1. Arrange
    LogStream log;
    java::Formatter f(&log);
    f.format("%s", "abc");

    // Action
    f.out()->append("xyz", 1, 2).append('-');

    // Assert
    EXPECT_STREQ("", log.text.toString().c_str());

    // Action
    f.flush();

    // Assert
    EXPECT_STREQ("abcy-", log.text.toString().c_str());
    EXPECT_EQ(1, log.flushes);

    // Action
    f.format("d");
    f.close();

    // Assert
    EXPECT_STREQ("abcy-d", log.text.toString().c_str());
    EXPECT_EQ(2, log.flushes);
    EXPECT_EQ(1, log.closes);
}

TEST(FormatterTest, printStreamIsTheDestination) {
    // 1. Arrange
    LogStream log;
    java::PrintStream ps(&log);
    java::Formatter f(&ps);
    f.format("%s", "abc");

    // Action
    java::Appendable* out = f.out();

    // Assert
    EXPECT_EQ(static_cast<java::Appendable *>(&ps), out);
    EXPECT_STREQ("abc", log.text.toString().c_str());

    // Action
    f.close();

    // Assert
    EXPECT_EQ(1, log.closes);
}

TEST(FormatterTest, exceptionsOfTheDestination) {
    // 1. Arrange
    FailingAppendable failing;
    java::Formatter f(&failing);
    f.format("x");

    // Action
    const java::IOException* ioException1 = f.ioException();

    // Assert
    ASSERT_NE(nullptr, ioException1);

    // Action
    const java::IOException* ioException2 = f.ioException();
    f.close();
    const java::IOException* ioException3 = f.ioException();

    // Assert
    EXPECT_STREQ("bad", ioException2->getMessage().c_str());
    EXPECT_STREQ("bad", ioException3->getMessage().c_str());
}

TEST(FormatterTest, appendables) {
    // 1. Arrange
    java::StringBuilder sb;
    LogStream log;
    java::PrintStream ps(&log);

    // Action
    sb.append(java::String("abcdef"), 2, 4).append('z');

    // Assert
    EXPECT_STREQ("cdz", sb.toString().c_str());

    // Action / Assert
    EXPECT_THROW(sb.append(java::String("abc"), 2, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(sb.append(java::String("abc"), 0, 9), java::IndexOutOfBoundsException);

    // Action
    ps.append("abcdef", 2, 4).append("Q").append('z');

    // Assert
    EXPECT_STREQ("cdQz", log.text.toString().c_str());

    // Action / Assert
    EXPECT_THROW(ps.append("abc", 2, 1), java::IndexOutOfBoundsException);
}
