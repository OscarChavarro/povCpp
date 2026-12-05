#include <cstdio>
#include <cstdlib>
#include <string>

#include <stdlib.h>

#include <gtest/gtest.h>
#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "vsdk/toolkit/io/wrapper/FileUncompressWrapper.h"
#include "vsdk/toolkit/io/wrapper/PipeInputStream.h"
#include "vsdk/toolkit/io/wrapper/PipeOutputStream.h"

// Files written and read through the compression programs, the commands of
// the pipes and directly. The programs are the ones of a POSIX system (gzip
// and bzip2).

namespace {

const char *const TEXT = "first line\nsecond line\n";

// A new empty directory in $TMPDIR (or /tmp), removed with its content
class TemporaryDirectory {
  private:
    char path[512];

  public:
    TemporaryDirectory() {
        const char *dir = std::getenv("TMPDIR");
        if ( dir == nullptr || dir[0] == '\0' ) {
            dir = "/tmp";
        }
        std::snprintf(path, sizeof(path), "%s/vitralTestXXXXXX", dir);
        if ( mkdtemp(path) == nullptr ) {
            path[0] = '\0';
        }
    }

    ~TemporaryDirectory() {
        if ( path[0] != '\0' ) {
            const std::string command = std::string("rm -rf '") + path + "'";
            if ( std::system(command.c_str()) != 0 ) {
                std::fprintf(stderr, "%s was not removed\n", path);
            }
        }
    }

    std::string name() const { return path; }

    std::string child(const char *name) const { return std::string(path) + "/" + name; }
};

void write(java::OutputStream *stream, const char *text) {
    for ( const char *c = text; *c != '\0'; c++ ) {
        stream->write(static_cast<unsigned char>(*c));
    }
}

std::string readAll(java::InputStream *stream) {
    std::string text;
    int value = stream->read();
    while ( value >= 0 ) {
        text += static_cast<char>(value);
        value = stream->read();
    }
    return text;
}

std::string contentOf(const std::string &name) {
    std::string text;
    std::FILE *fd = std::fopen(name.c_str(), "rb");
    if ( fd == nullptr ) {
        return text;
    }
    int value = std::fgetc(fd);
    while ( value != EOF ) {
        text += static_cast<char>(value);
        value = std::fgetc(fd);
    }
    std::fclose(fd);
    return text;
}

} // namespace

TEST(FileUncompressWrapperTest, given_compressedFileNames_when_writingAndReadingThem_then_passThroughTheirPrograms)
{
    // 1. Arrange
    TemporaryDirectory temporary;
    // Names with spaces and quotes are quoted for the shell
    const char *names[] = {"plain text's.gz", "text.bz2"};
    const char *magics[] = {"\x1f\x8b", "BZ"};

    for ( int i = 0; i < 2; i++ ) {
        const std::string name = temporary.child(names[i]);
        int writePipe = -1;
        int readPipe = -1;

        // Action
        java::OutputStream *output = FileUncompressWrapper::openOutputStreamCompressWrapper(name.c_str(), &writePipe);
        ASSERT_NE(nullptr, output);
        write(output, TEXT);
        FileUncompressWrapper::closeOutputStream(output);
        java::InputStream *input = FileUncompressWrapper::openInputStreamCompressWrapper(name.c_str(), &readPipe);
        ASSERT_NE(nullptr, input);
        const std::string read = readAll(input);
        FileUncompressWrapper::closeInputStream(input);

        // Assert
        EXPECT_EQ(1, writePipe);
        EXPECT_EQ(1, readPipe);
        EXPECT_EQ(magics[i], contentOf(name).substr(0, 2));
        EXPECT_EQ(TEXT, read);
    }
}

TEST(FileUncompressWrapperTest, given_plainFileName_when_writingAndReadingIt_then_isNotAPipe)
{
    // 1. Arrange
    TemporaryDirectory temporary;
    const std::string name = temporary.child("text.txt");
    int writePipe = -1;
    int readPipe = -1;

    // Action
    java::OutputStream *output = FileUncompressWrapper::openOutputStreamCompressWrapper(name.c_str(), &writePipe);
    ASSERT_NE(nullptr, output);
    write(output, TEXT);
    FileUncompressWrapper::closeOutputStream(output);
    java::InputStream *input = FileUncompressWrapper::openInputStreamCompressWrapper(name.c_str(), &readPipe);
    ASSERT_NE(nullptr, input);
    const std::string read = readAll(input);
    FileUncompressWrapper::closeInputStream(input);

    // Assert
    EXPECT_EQ(0, writePipe);
    EXPECT_EQ(0, readPipe);
    EXPECT_EQ(TEXT, contentOf(name));
    EXPECT_EQ(TEXT, read);
}

TEST(FileUncompressWrapperTest, given_commandNames_when_writingAndReadingThem_then_passThroughTheCommands)
{
    // 1. Arrange
    TemporaryDirectory temporary;
    const std::string file = temporary.child("copy.txt");
    const std::string writeCommand = "|cat > '" + file + "'";
    const std::string readCommand = "|tr a-z A-Z < '" + file + "'";
    int writePipe = -1;
    int readPipe = -1;

    // Action
    java::OutputStream *output = FileUncompressWrapper::openOutputStreamCompressWrapper(writeCommand.c_str(), &writePipe);
    ASSERT_NE(nullptr, output);
    write(output, TEXT);
    FileUncompressWrapper::closeOutputStream(output);
    java::InputStream *input = FileUncompressWrapper::openInputStreamCompressWrapper(readCommand.c_str(), &readPipe);
    ASSERT_NE(nullptr, input);
    const std::string read = readAll(input);
    FileUncompressWrapper::closeInputStream(input);

    // Assert
    EXPECT_EQ(1, writePipe);
    EXPECT_EQ(1, readPipe);
    EXPECT_EQ(TEXT, contentOf(file));
    EXPECT_EQ("FIRST LINE\nSECOND LINE\n", read);
}

TEST(FileUncompressWrapperTest, given_namesThatCanNotBeOpened_when_openingThem_then_giveNoStream)
{
    // 1. Arrange
    TemporaryDirectory temporary;
    const std::string slash = temporary.name() + "/";
    const std::string directory = temporary.name();
    const std::string missing = temporary.child("missing.txt");
    const char *names[] = {nullptr, "", slash.c_str(), directory.c_str(), missing.c_str()};
    int isPipe = -1;

    for ( int i = 0; i < 5; i++ ) {
        // Action
        java::InputStream *input = FileUncompressWrapper::openInputStreamCompressWrapper(names[i], &isPipe);

        // Assert
        EXPECT_EQ(nullptr, input) << "reading " << (names[i] == nullptr ? "null" : names[i]);
        EXPECT_EQ(0, isPipe);

        // The missing file is created
        if ( i < 4 ) {
            // Action
            java::OutputStream *output = FileUncompressWrapper::openOutputStreamCompressWrapper(names[i], &isPipe);

            // Assert
            EXPECT_EQ(nullptr, output) << "writing " << (names[i] == nullptr ? "null" : names[i]);
            EXPECT_EQ(0, isPipe);
        }
    }
    FileUncompressWrapper::closeInputStream(nullptr);
    FileUncompressWrapper::closeOutputStream(nullptr);
}

TEST(FileUncompressWrapperTest, given_pipesWithoutCommand_when_usingThem_then_areClosedAndIgnoreTheirUse)
{
    // 1. Arrange
    PipeInputStream input(nullptr);
    PipeOutputStream output("");
    unsigned char buffer[4] = {0, 0, 0, 0};

    // Action
    output.write(1);
    output.write(buffer, 0, 4);
    output.flush();
    output.dispose();
    const int value = input.read();
    const int count = input.read(buffer, 0, 4);
    input.dispose();

    // Assert
    EXPECT_FALSE(input.isOpen());
    EXPECT_FALSE(output.isOpen());
    EXPECT_EQ(-1, value);
    EXPECT_EQ(-1, count);
}

TEST(FileUncompressWrapperTest, given_pipes_when_usingThemWithNullBuffersOrNegativeRanges_then_readAndWriteNothing)
{
    // 1. Arrange
    TemporaryDirectory temporary;
    const std::string file = temporary.child("bytes");
    PipeOutputStream output(("cat > '" + file + "'").c_str());
    PipeInputStream input("printf abc");
    unsigned char buffer[4] = {0, 0, 0, 0};

    // Action
    output.write(nullptr, 0, 1);
    output.write(buffer, -1, 2);
    output.write(buffer, 0, 0);
    output.write('x');
    output.close();
    const int nullCount = input.read(nullptr, 0, 1);
    const int negativeCount = input.read(buffer, 0, -1);
    const int emptyCount = input.read(buffer, 0, 0);
    const int first = input.read();
    const int count = input.read(buffer, 0, 4);
    input.close();

    // Assert
    EXPECT_EQ("x", contentOf(file));
    EXPECT_EQ(-1, nullCount);
    EXPECT_EQ(-1, negativeCount);
    EXPECT_EQ(0, emptyCount);
    EXPECT_EQ('a', first);
    EXPECT_EQ(2, count);
    EXPECT_EQ('b', buffer[0]);
    EXPECT_EQ('c', buffer[1]);
}
