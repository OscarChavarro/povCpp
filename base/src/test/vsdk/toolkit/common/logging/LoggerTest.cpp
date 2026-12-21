#include <string>
#include <gtest/gtest.h>
#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/LogFile.h"
#include "vsdk/toolkit/common/logging/Logger.h"

namespace {

class MemoryOutputStream : public java::OutputStream {
  public:
    std::string bytes;

    void write(int value) override { bytes.push_back(static_cast<char>(value)); }
    void write(const unsigned char *buffer, int offset, int length) override {
        bytes.append(reinterpret_cast<const char *>(buffer) + offset, length);
    }
    void flush() override {}
    void close() override {}
};

class LoggerTest : public ::testing::Test {
  protected:
    void TearDown() override { Logger::setOutput(nullptr); }
};

TEST_F(LoggerTest, given_noOutput_when_reportMessage_then_itGoesToStandardError) {
    // Action
    testing::internal::CaptureStderr();
    Logger::reportMessage("LoggerTest", Logger::WARNING, "LoggerTest.sample", "the default output");
    const std::string report = testing::internal::GetCapturedStderr();

    // Assert
    EXPECT_EQ(Logger::getOutput(), nullptr);
    EXPECT_EQ(report, "the default output\n");
}

TEST_F(LoggerTest, given_openLog_when_reportMessageWithException_then_theLineGoesToTheLog) {
    // 1. Arrange
    MemoryOutputStream file;
    LogFile log;
    log.open(&file);
    Logger::setOutput(&log);
    const java::IOException cause("the cause");

    // Action
    testing::internal::CaptureStderr();
    Logger::reportMessageWithException("LoggerTest", Logger::ERROR, "LoggerTest.sample", "into the log", &cause);
    const std::string report = testing::internal::GetCapturedStderr();

    // Assert
    EXPECT_EQ(file.bytes, "into the log | exception: the cause\n");
    EXPECT_EQ(report, "");
}

TEST_F(LoggerTest, given_closedLog_when_reportMessage_then_itGoesToStandardErrorAgain) {
    // 1. Arrange
    MemoryOutputStream file;
    LogFile log;
    log.open(&file);
    Logger::setOutput(&log);
    log.close();

    // Action
    testing::internal::CaptureStderr();
    Logger::reportMessage("LoggerTest", Logger::WARNING, "LoggerTest.sample", "after the log");
    const std::string report = testing::internal::GetCapturedStderr();

    // Assert
    EXPECT_EQ(report, "after the log\n");
    EXPECT_EQ(file.bytes, "");
}

}
