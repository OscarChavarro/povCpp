#include <gtest/gtest.h>
#include "java/lang/Process.h"
#include "java/lang/ProcessBuilder.h"

TEST(ProcessBuilderTest, PipesBothStandardStreams)
{
    // 1. Arrange
    java::ProcessBuilder builder("tr a-z A-Z");
    java::Process *process = builder.start();
    const unsigned char text[] = "abc\n";
    process->getOutputStream()->write(text, 0, 4);
    process->getOutputStream()->close();
    unsigned char buffer[16];
    int count = 0;
    int read;

    // Action
    while ( (read = process->getInputStream()->read(buffer, count, 16 - count)) > 0 ) {
        count += read;
    }

    // Assert
    EXPECT_EQ(4, count);
    EXPECT_EQ('A', buffer[0]);
    EXPECT_EQ('C', buffer[2]);

    // Action
    const int exitCode = process->waitFor();

    // Assert
    EXPECT_EQ(0, exitCode);

    // Action
    const int exitValue = process->exitValue();

    // Assert
    EXPECT_EQ(0, exitValue);
    delete process;
}

TEST(ProcessBuilderTest, ExitValueOfTheCommand)
{
    // 1. Arrange
    java::ProcessBuilder builder("exit 3");
    builder.redirectInput(java::ProcessBuilder::Redirect::INHERIT);
    java::Process *process = builder.start();

    // Action
    const int readValue = process->getInputStream()->read();

    // Assert
    EXPECT_EQ(-1, readValue);

    // Action
    const int exitCode = process->waitFor();

    // Assert
    EXPECT_EQ(3, exitCode);
    delete process;
}
