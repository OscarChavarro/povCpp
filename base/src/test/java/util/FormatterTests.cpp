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

TEST(FormatterTests, ownStringBuilder) {
    java::Formatter f;
    EXPECT_EQ(&f, &f.format("%d-%s", 1, "a").format("!"));
    const java::StringBuilder *out = dynamic_cast<const java::StringBuilder *>(f.out());
    ASSERT_NE(nullptr, out);
    EXPECT_STREQ("1-a!", out->toString().c_str());
    EXPECT_STREQ("1-a!", f.toString().c_str());
    f.flush();
    EXPECT_EQ(nullptr, f.ioException());

    java::Formatter g(static_cast<java::Appendable *>(nullptr));
    EXPECT_NE(nullptr, dynamic_cast<java::StringBuilder *>(g.out()));
}

TEST(FormatterTests, closed) {
    java::Formatter f;
    f.close();
    f.close();
    EXPECT_THROW(f.out(), java::FormatterClosedException);
    EXPECT_THROW(f.toString(), java::FormatterClosedException);
    EXPECT_THROW(f.flush(), java::FormatterClosedException);
    EXPECT_THROW(f.format("x"), java::IllegalStateException);
    EXPECT_EQ(nullptr, f.ioException());
}

TEST(FormatterTests, givenStringBuilder) {
    java::StringBuilder sb("p");
    java::Formatter f(&sb);
    f.format("%d", 5);
    EXPECT_EQ(&sb, f.out());
    EXPECT_STREQ("p5", f.toString().c_str());
    f.close();
    EXPECT_STREQ("p5", sb.toString().c_str());
}

TEST(FormatterTests, outputStreamIsBuffered) {
    LogStream log;
    java::Formatter f(&log);
    f.format("%s", "abc");
    f.out()->append("xyz", 1, 2).append('-');
    EXPECT_STREQ("", log.text.toString().c_str());
    f.flush();
    EXPECT_STREQ("abcy-", log.text.toString().c_str());
    EXPECT_EQ(1, log.flushes);
    f.format("d");
    f.close();
    EXPECT_STREQ("abcy-d", log.text.toString().c_str());
    EXPECT_EQ(2, log.flushes);
    EXPECT_EQ(1, log.closes);
}

TEST(FormatterTests, printStreamIsTheDestination) {
    LogStream log;
    java::PrintStream ps(&log);
    java::Formatter f(&ps);
    f.format("%s", "abc");
    EXPECT_EQ(static_cast<java::Appendable *>(&ps), f.out());
    EXPECT_STREQ("abc", log.text.toString().c_str());
    f.close();
    EXPECT_EQ(1, log.closes);
}

TEST(FormatterTests, exceptionsOfTheDestination) {
    FailingAppendable failing;
    java::Formatter f(&failing);
    f.format("x");
    ASSERT_NE(nullptr, f.ioException());
    EXPECT_STREQ("bad", f.ioException()->getMessage().c_str());
    f.close();
    EXPECT_STREQ("bad", f.ioException()->getMessage().c_str());
}

TEST(FormatterTests, appendables) {
    java::StringBuilder sb;
    sb.append(java::String("abcdef"), 2, 4).append('z');
    EXPECT_STREQ("cdz", sb.toString().c_str());
    EXPECT_THROW(sb.append(java::String("abc"), 2, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(sb.append(java::String("abc"), 0, 9), java::IndexOutOfBoundsException);

    LogStream log;
    java::PrintStream ps(&log);
    ps.append("abcdef", 2, 4).append("Q").append('z');
    EXPECT_STREQ("cdQz", log.text.toString().c_str());
    EXPECT_THROW(ps.append("abc", 2, 1), java::IndexOutOfBoundsException);
}
