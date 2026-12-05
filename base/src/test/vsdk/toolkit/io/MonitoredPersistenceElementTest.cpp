#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "vsdk/toolkit/io/ConcurrentPersistenceEventQueue.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"

// Port of java/base/src/test/vsdk/toolkit/io/MonitoredPersistenceElementTest.java.
// C++ captures no call sites and has no socket reporter: those tests are
// replaced by the one of ConcurrentPersistenceEventQueue.

/// 20 bytes: int32 LE, uint16 BE, float32 LE, "ab" in 4, 2 skipped, "xy\0", 7
static const unsigned char SAMPLE[] = {4, 3, 2, 1, 0x12, 0x34, 0, 0, 0xc0, 0x3f,
                                       'a', 'b', 0, 0, 0xee, 0xee, 'x', 'y', 0, 7};

class EventList : public PersistenceEventSink {
  public:
    std::vector<PersistenceEvent> events;

    virtual void accept(const PersistenceEvent &event) { events.push_back(event); }
};

static std::string
describe(const PersistenceEvent &e)
{
    std::string text = std::to_string(e.sequence) + " " + PersistenceEvent::operationName(e.operation) + " " +
                       PersistenceEvent::dataTypeName(e.dataType) + " " +
                       PersistenceEvent::byteOrderName(e.byteOrder) + " " + std::to_string(e.offset) + "+" +
                       std::to_string(e.length);
    if ( e.operation == PERSISTENCE_OP_SEEK ) {
        text += "->" + std::to_string(e.targetOffset);
    }
    if ( e.hasValue ) {
        text += std::string(" value=") + e.value.c_str();
    }
    text += " label=" + std::to_string(e.labelId) + "/" + std::to_string(e.parentLabelId);
    if ( e.operation == PERSISTENCE_OP_LABEL_START || e.operation == PERSISTENCE_OP_LABEL_END ) {
        text += std::string(" ") + e.labelType.c_str() + ":" + e.labelName.c_str();
    }
    if ( e.hasError ) {
        text += e.operation == PERSISTENCE_OP_ERROR ? std::string(" error") :
                                                             std::string(" error=") + e.error.c_str();
    }
    return text;
}

static std::vector<std::string>
describeAll(const EventList &list)
{
    std::vector<std::string> texts;
    for ( size_t i = 0; i < list.events.size(); i++ ) {
        texts.push_back(describe(list.events[i]));
    }
    return texts;
}

TEST(MonitoredPersistenceElementTest, given_aReadSequenceWithLabels_when_monitored_then_reportsEachOperation)
{
    // 1. Arrange
    EventList list;
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    MonitoredPersistenceElement in(bytes, &list);
    int intValue = 0;
    float floatValue = 0;
    java::String text;

    // Action
    PersistenceLabel *header = in.startLabel("Header", "header");
    EXPECT_EQ(PERSISTENCE_OK, in.readInt32LE(&intValue));
    EXPECT_EQ(0x01020304, intValue);
    in.startLabel("vsdk.toolkit.common.linealAlgebra.Vector3Dd", "position");
    EXPECT_EQ(PERSISTENCE_OK, in.readUInt16BE(&intValue));
    EXPECT_EQ(0x1234, intValue);
    in.endLabel(header);
    in.endLabel(&PersistenceLabel::NONE);
    EXPECT_EQ(PERSISTENCE_OK, in.readFloat32LE(&floatValue));
    EXPECT_FLOAT_EQ(1.5f, floatValue);
    EXPECT_EQ(PERSISTENCE_OK, in.readFixedSizeAsciiString(4, &text));
    EXPECT_STREQ("ab", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in.skip(2));
    EXPECT_EQ(PERSISTENCE_OK, in.readAsciiString(&text));
    EXPECT_STREQ("xy", text.c_str());
    EXPECT_EQ(PERSISTENCE_OK, in.seek(0));
    EXPECT_EQ(PERSISTENCE_OK, in.seek(19));
    EXPECT_EQ(PERSISTENCE_OK, in.readUInt8(&intValue));
    EXPECT_EQ(7, intValue);
    EXPECT_EQ(PERSISTENCE_END_OF_STREAM, in.readUInt8(&intValue));
    in.startLabel("Trailer", "trailer");
    EXPECT_EQ(PERSISTENCE_OK, in.close());

    // Assert
    std::vector<std::string> expected = {
        "0 LABEL_START NONE NOT_APPLICABLE 0+0 label=0/-1 Header:header",
        "1 READ INT32 LITTLE_ENDIAN 0+4 value=16909060 label=-1/0",
        "2 LABEL_START NONE NOT_APPLICABLE 4+0 label=1/0 vsdk.toolkit.common.linealAlgebra.Vector3Dd:position",
        "3 READ UINT16 BIG_ENDIAN 4+2 value=4660 label=-1/1",
        "4 LABEL_END NONE NOT_APPLICABLE 4+2 label=1/0 vsdk.toolkit.common.linealAlgebra.Vector3Dd:position "
        "error=implicitly closed",
        "5 LABEL_END NONE NOT_APPLICABLE 0+6 label=0/-1 Header:header",
        "6 READ FLOAT32 LITTLE_ENDIAN 6+4 value=1.5 label=-1/-1",
        "7 READ FIXED_ASCII_STRING NOT_APPLICABLE 10+4 value=ab label=-1/-1",
        "8 SKIP NONE NOT_APPLICABLE 14+2 label=-1/-1",
        "9 READ ASCII_STRING NOT_APPLICABLE 16+3 value=xy label=-1/-1",
        "10 SEEK NONE NOT_APPLICABLE 19+0->0 label=-1/-1",
        "11 SEEK NONE NOT_APPLICABLE 0+0->19 label=-1/-1",
        "12 READ UINT8 NOT_APPLICABLE 19+1 value=7 label=-1/-1",
        "13 ERROR UINT8 NOT_APPLICABLE 20+0 label=-1/-1 error",
        "14 LABEL_START NONE NOT_APPLICABLE 20+0 label=2/-1 Trailer:trailer",
        "15 LABEL_END NONE NOT_APPLICABLE 20+0 label=2/-1 Trailer:trailer error=implicitly closed",
        "16 CLOSE NONE NOT_APPLICABLE 20+0 label=-1/-1"};
    EXPECT_EQ(expected, describeAll(list));
    EXPECT_STREQ("PERSISTENCE_END_OF_STREAM", list.events[13].error.c_str());
    delete bytes;
}

TEST(MonitoredPersistenceElementTest, given_writes_when_monitored_then_reportsTheirWidths)
{
    // 1. Arrange
    EventList list;
    java::ByteArrayOutputStream bytes;
    FilePersistenceElement file(&bytes);
    MonitoredPersistenceElement out(&file, &list);
    const unsigned char data[] = {1, 2, 3};
    out.setValueCapture(false);

    // Action
    EXPECT_EQ(PERSISTENCE_OK, out.writeInt64BE(-1));
    EXPECT_EQ(PERSISTENCE_OK, out.writeUtf8Line("\xc3\xb1" "and\xc3\xba"));
    EXPECT_EQ(PERSISTENCE_OK, out.writeBytes(data, 1, 2));
    EXPECT_EQ(PERSISTENCE_OK, out.close());

    // Assert
    std::vector<std::string> expected = {
        "0 WRITE INT64 BIG_ENDIAN 0+8 label=-1/-1",
        "1 WRITE UTF8_LINE NOT_APPLICABLE 8+8 label=-1/-1",
        "2 WRITE BYTES NOT_APPLICABLE 16+2 label=-1/-1",
        "3 CLOSE NONE NOT_APPLICABLE 18+0 label=-1/-1"};
    EXPECT_EQ(expected, describeAll(list));
    EXPECT_EQ(18, bytes.size());
}

TEST(MonitoredPersistenceElementTest, given_stackedMonitors_when_queryingPositions_then_forwardLabelsAndReportTheQueries)
{
    // 1. Arrange
    EventList innerList;
    EventList outerList;
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    MonitoredPersistenceElement inner(bytes, &innerList);
    MonitoredPersistenceElement outer(&inner, &outerList);
    int value = 0;
    long position = 0;
    outer.setPositionQueryCapture(true);

    // Action
    PersistenceLabel *label = outer.startLabel("Header", "header");
    outer.readInt32LE(&value);
    label->close();
    outer.position(&position);

    // Assert
    EXPECT_EQ(4, position);
    ASSERT_EQ(3u, innerList.events.size());
    EXPECT_EQ(PERSISTENCE_OP_LABEL_START, innerList.events[0].operation);
    EXPECT_EQ(PERSISTENCE_OP_READ, innerList.events[1].operation);
    EXPECT_EQ(PERSISTENCE_OP_LABEL_END, innerList.events[2].operation);
    ASSERT_EQ(4u, outerList.events.size());
    EXPECT_EQ(PERSISTENCE_OP_SEEK, outerList.events[3].operation);
    delete bytes;
}

TEST(MonitoredPersistenceElementTest, given_events_when_writtenAsJson_then_followTheWireFormat)
{
    // 1. Arrange
    PersistenceEvent read;
    read.sequence = 3;
    read.operation = PERSISTENCE_OP_READ;
    read.dataType = PERSISTENCE_ASCII_STRING;
    read.offset = 16;
    read.length = 5;
    read.hasValue = true;
    read.value = "a\"b\n";
    read.parentLabelId = 2;
    PersistenceEvent seek;
    seek.sequence = 4;
    seek.operation = PERSISTENCE_OP_SEEK;
    seek.offset = 21;
    seek.targetOffset = 100;

    // Action / Assert
    EXPECT_STREQ("{\"sequence\":3,\"operation\":\"READ\",\"dataType\":\"ASCII_STRING\","
                 "\"byteOrder\":\"NOT_APPLICABLE\",\"offset\":16,\"length\":5,\"value\":\"a\\\"b\\n\","
                 "\"labelId\":-1,\"parentLabelId\":2}",
                 read.toJson().c_str());
    EXPECT_STREQ("{\"sequence\":4,\"operation\":\"SEEK\",\"dataType\":\"NONE\",\"byteOrder\":\"NOT_APPLICABLE\","
                 "\"offset\":21,\"length\":0,\"targetOffset\":100,\"labelId\":-1,\"parentLabelId\":-1}",
                 seek.toJson().c_str());
}

TEST(MonitoredPersistenceElementTest, given_aProducerThread_when_drainingTheQueue_then_getsEveryEventInOrder)
{
    // 1. Arrange
    ConcurrentPersistenceEventQueue queue;
    FilePersistenceElement *bytes = FilePersistenceElement::ofBytes(SAMPLE, 20);
    java::String lines;
    int drained = 0;

    // Action
    std::thread producer([&queue, bytes]() {
        MonitoredPersistenceElement in(bytes, &queue);
        int value = 0;
        for ( int i = 0; i < 20; i++ ) {
            in.readUInt8(&value);
        }
    });
    while ( drained < 20 ) {
        drained += queue.drainAsNdjson(&lines);
    }
    producer.join();

    // Assert
    EXPECT_TRUE(queue.isEmpty());
    EXPECT_EQ(0, lines.indexOf("{\"sequence\":0,\"operation\":\"READ\",\"dataType\":\"UINT8\""));
    EXPECT_EQ(lines.length() - 1, lines.lastIndexOf('\n'));
    EXPECT_NE(-1, lines.indexOf("\"offset\":19,\"length\":1,\"value\":\"7\""));
    delete bytes;
}
