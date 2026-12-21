#include <cstdio>
#include <string>

#include <unistd.h>

#include <gtest/gtest.h>

#include "java/io/File.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequest.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequestFileWriter.h"

/*
C++ counterpart of Java's `GuiViewerRequestFileWriterTest`: the requests a
viewer appends to an NDJSON file for its host.
*/
namespace {

std::string path(const char* name)
{
    return testing::TempDir() + "guiViewerRequests_" + name + "_" + std::to_string((long)getpid()) +
           ".ndjson";
}

/// The whole text of a file, or an empty string when it cannot be read
std::string readText(const std::string& path)
{
    std::string text;
    FILE* in = std::fopen(path.c_str(), "rb");
    if ( in == nullptr ) {
        return text;
    }
    char buffer[256];
    size_t count;
    while ( (count = std::fread(buffer, 1, sizeof(buffer), in)) > 0 ) {
        text.append(buffer, count);
    }
    std::fclose(in);
    return text;
}

}

TEST(GuiViewerRequestFileWriterTest, given_twoRequests_when_written_then_twoLinesAppended)
{
    // 1. Arrange
    std::string file = path("two");
    std::remove(file.c_str());
    GuiViewerRequestFileWriter writer(java::File(file.c_str()));

    // Action
    writer.unselectAllElementsRequested();
    writer.unselectAllElementsRequested();
    std::string text = readText(file);
    std::remove(file.c_str());

    // Assert
    std::string line = "{\"request\":\"unselectAllElementsRequested\"}";
    EXPECT_EQ(line + "\n" + line + "\n", text);
    size_t start = 0;
    size_t end;
    while ( (end = text.find('\n', start)) != std::string::npos ) {
        GuiViewerRequest* read = GuiViewerRequest::fromJson(text.substr(start, end - start).c_str());
        ASSERT_NE(nullptr, read);
        EXPECT_TRUE(read->equals(GuiViewerRequest::unselectAllElementsRequested()));
        delete read;
        start = end + 1;
    }
}

TEST(GuiViewerRequestFileWriterTest, given_folderThatDoesNotExist_when_written_then_noException)
{
    // 1. Arrange
    std::string file = testing::TempDir() + "guiViewerRequestsMissingFolder_" + std::to_string((long)getpid()) +
                       "/requests.ndjson";
    GuiViewerRequestFileWriter writer(java::File(file.c_str()));

    // Action and Assert
    EXPECT_NO_THROW(writer.unselectAllElementsRequested());
    EXPECT_FALSE(java::File(file.c_str()).exists());
}
