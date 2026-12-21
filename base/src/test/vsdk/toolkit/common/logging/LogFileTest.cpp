#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>
#include <gtest/gtest.h>
#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/LogFile.h"

namespace {

class MemoryOutputStream : public java::OutputStream {
  public:
    std::string bytes;
    bool closed = false;
    bool failing = false;

    void write(int value) override {
        if ( failing ) {
            throw java::IOException("disk full");
        }
        bytes.push_back(static_cast<char>(value));
    }
    void write(const unsigned char *buffer, int offset, int length) override {
        if ( failing ) {
            throw java::IOException("disk full");
        }
        bytes.append(reinterpret_cast<const char *>(buffer) + offset, length);
    }
    void flush() override {}
    void close() override { closed = true; }
};

class LogFileTest : public ::testing::Test {
  protected:
    std::string folder;

    void SetUp() override {
        char path[] = "/tmp/vitralLogFileTestXXXXXX";
        ASSERT_NE(mkdtemp(path), nullptr);
        folder = path;
    }
    void TearDown() override {
        std::remove((folder + "/net.log").c_str());
        std::remove((folder + "/debug0.txt").c_str());
        rmdir(folder.c_str());
    }
    static std::string contents(const std::string &file) {
        std::ifstream in(file.c_str(), std::ios::binary);
        std::stringstream text;
        text << in.rdbuf();
        return text.str();
    }
};

TEST_F(LogFileTest, given_fileName_when_written_then_theFileHoldsThePiecesInOrder) {
    // 1. Arrange
    const std::string file = folder + "/net.log";
    LogFile log;

    // Action
    const bool opened = log.open(java::String(file.c_str()));
    log.write("first ");
    log.write("");
    log.write("line\n");
    log.write("\xC3\xA1rbol\n");
    log.close();

    // Assert
    EXPECT_TRUE(opened);
    EXPECT_FALSE(log.isOpen());
    EXPECT_EQ(contents(file), "first line\n\xC3\xA1rbol\n");
}

TEST_F(LogFileTest, given_existingFile_when_opened_then_itIsTruncated) {
    // 1. Arrange
    const std::string file = folder + "/debug0.txt";
    { std::ofstream out(file.c_str()); out << "old contents"; }
    LogFile log;

    // Action
    log.open(java::String(file.c_str()));
    log.close();

    // Assert
    EXPECT_EQ(contents(file), "");
}

TEST_F(LogFileTest, given_missingFolder_when_opened_then_itIsNotOpen) {
    // 1. Arrange
    LogFile log;

    // Action
    const bool opened = log.open(java::String((folder + "/missing/net.log").c_str()));
    log.write("lost");

    // Assert
    EXPECT_FALSE(opened);
    EXPECT_FALSE(log.isOpen());
}

TEST_F(LogFileTest, given_stream_when_writtenAndClosed_then_itGetsTheTextAndIsClosed) {
    // 1. Arrange
    MemoryOutputStream bytes;
    LogFile log;

    // Action
    const bool opened = log.open(&bytes);
    log.write("to the stream");
    log.close();
    log.write(" after closing");

    // Assert
    EXPECT_TRUE(opened);
    EXPECT_EQ(bytes.bytes, "to the stream");
    EXPECT_TRUE(bytes.closed);
}

TEST_F(LogFileTest, given_failingStream_when_written_then_theLogClosesItself) {
    // 1. Arrange
    MemoryOutputStream failing;
    failing.failing = true;
    LogFile log;
    log.open(&failing);

    // Action
    log.write("lost");

    // Assert
    EXPECT_FALSE(log.isOpen());
}

TEST_F(LogFileTest, given_nullStream_when_opened_then_itIsNotOpen) {
    // Action
    LogFile log;
    const bool opened = log.open(static_cast<java::OutputStream *>(nullptr));

    // Assert
    EXPECT_FALSE(opened);
}

}
