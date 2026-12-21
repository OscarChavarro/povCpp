#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/controllers/GuiViewerListener.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequest.h"

/*
C++ counterpart of Java's `GuiViewerRequestTest`: the NDJSON lines of the
requests of a viewer to its host, shared by every port of Vitral.
*/
namespace {

/// A listener that counts the requests it receives
class RecordingGuiViewerListener : public GuiViewerListener {
  public:
    int unselectAllElementsRequestedCalls;
    java::String elementName;
    java::String type;

    RecordingGuiViewerListener() : unselectAllElementsRequestedCalls(0), elementName(), type()
    {
    }

    void unselectAllElementsRequested() override
    {
        unselectAllElementsRequestedCalls++;
    }

    void selectElementRequested(const java::String& inElementName, const java::String& inType) override
    {
        elementName = inElementName;
        type = inType;
    }
};

}

TEST(GuiViewerRequestTest, given_unselectAllElementsRequested_when_toJson_then_itsLine)
{
    // 1. Arrange
    GuiViewerRequest request = GuiViewerRequest::unselectAllElementsRequested();

    // Action
    java::String line = request.toJson();

    // Assert
    EXPECT_STREQ("{\"request\":\"unselectAllElementsRequested\"}", line.c_str());
    EXPECT_STREQ(GuiViewerRequest::UNSELECT_ALL_ELEMENTS_REQUESTED, request.getRequest().c_str());
}

TEST(GuiViewerRequestTest, given_itsLine_when_fromJson_then_theSameRequest)
{
    // 1. Arrange
    GuiViewerRequest request = GuiViewerRequest::unselectAllElementsRequested();
    java::String line = request.toJson();

    // Action
    GuiViewerRequest* read = GuiViewerRequest::fromJson(line);
    GuiViewerRequest* readWithLineEnd = GuiViewerRequest::fromJson(line + "\n");

    // Assert
    ASSERT_NE(nullptr, read);
    ASSERT_NE(nullptr, readWithLineEnd);
    EXPECT_TRUE(read->equals(request));
    EXPECT_STREQ(GuiViewerRequest::UNSELECT_ALL_ELEMENTS_REQUESTED, read->getRequest().c_str());
    EXPECT_TRUE(readWithLineEnd->equals(request));
    EXPECT_STREQ(GuiViewerRequest::UNSELECT_ALL_ELEMENTS_REQUESTED, readWithLineEnd->getRequest().c_str());
    delete read;
    delete readWithLineEnd;
}

TEST(GuiViewerRequestTest, given_malformedLines_when_fromJson_then_null)
{
    // 1. Arrange: C++ port note: an empty line stands for the null line of Java
    const char* lines[] = {
        "not json",
        "[1]",
        "{}",
        "{\"request\":5}",
        "{\"request\":\"other\"}",
        "{\"request\":\"selectElementRequested\",\"type\":\"Vector2Di\"}",
        ""
    };

    for ( const char* line : lines ) {
        // Action
        GuiViewerRequest* read = GuiViewerRequest::fromJson(line);

        // Assert
        EXPECT_EQ(nullptr, read) << line;
        delete read;
    }
}

TEST(GuiViewerRequestTest, given_request_when_appliedTo_then_theListenerIsCalled)
{
    // 1. Arrange
    RecordingGuiViewerListener listener;

    // Action
    GuiViewerRequest::unselectAllElementsRequested().applyTo(&listener);

    // Assert
    EXPECT_EQ(1, listener.unselectAllElementsRequestedCalls);
}

TEST(GuiViewerRequestTest, given_selectElementRequested_when_writtenReadAndApplied_then_theSameElement)
{
    // 1. Arrange
    RecordingGuiViewerListener listener;
    GuiViewerRequest request = GuiViewerRequest::selectElementRequested(
        "wad.contents.E1M1.Geometry.vertices.vertex[7]", "Vector2Di");

    // Action
    java::String line = request.toJson();
    GuiViewerRequest* read = GuiViewerRequest::fromJson(line);
    ASSERT_NE(nullptr, read);
    read->applyTo(&listener);

    // Assert
    EXPECT_STREQ("{\"request\":\"selectElementRequested\","
        "\"elementName\":\"wad.contents.E1M1.Geometry.vertices.vertex[7]\",\"type\":\"Vector2Di\"}", line.c_str());
    EXPECT_TRUE(read->equals(request));
    EXPECT_STREQ("wad.contents.E1M1.Geometry.vertices.vertex[7]", listener.elementName.c_str());
    EXPECT_STREQ("Vector2Di", listener.type.c_str());
    EXPECT_EQ(0, listener.unselectAllElementsRequestedCalls);
    delete read;
}
