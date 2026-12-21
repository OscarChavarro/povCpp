#include <cstdio>
#include <cstring>

#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"

const char *MonitoredPersistenceElement::IMPLICITLY_CLOSED = "implicitly closed";

static const char *
statusName(int status)
{
    switch ( status ) {
      case PERSISTENCE_END_OF_STREAM: return "PERSISTENCE_END_OF_STREAM";
      case PERSISTENCE_IO_ERROR: return "PERSISTENCE_IO_ERROR";
      case PERSISTENCE_INVALID_ARGUMENT: return "PERSISTENCE_INVALID_ARGUMENT";
      case PERSISTENCE_NOT_SEEKABLE: return "PERSISTENCE_NOT_SEEKABLE";
      default: return "PERSISTENCE_OK";
    }
}

/// The shortest text that gives back the number: 9 digits for floats, 17 for doubles
static java::String
numberText(double value, int digits)
{
    char buffer[40];

    std::sprintf(buffer, "%.*g", digits, value);
    return java::String(buffer);
}

/// The text, cut at the longest value of an event
static java::String
shortText(const java::String &text)
{
    if ( text.length() > PersistenceEvent::MAXIMUM_VALUE_LENGTH ) {
        return text.substring(0, PersistenceEvent::MAXIMUM_VALUE_LENGTH);
    }
    return text;
}

MonitoredPersistenceElement::MonitoredPersistenceElement(PersistenceElement *inner, PersistenceEventSink *sink):
    inner(inner), sink(sink), openLabels(nullptr), currentPosition(0), nextSequence(0), nextLabelId(0),
    valueCapture(true), positionQueryCapture(false)
{
    long offset = 0;

    if ( inner->isSeekable() && inner->position(&offset) == PERSISTENCE_OK ) {
        currentPosition = offset;
    }
}

MonitoredPersistenceElement::~MonitoredPersistenceElement()
{
    while ( openLabels != nullptr ) {
        MonitoredPersistenceOpenLabel *top = openLabels;
        openLabels = top->below;
        delete top->label;
        delete top;
    }
}

PersistenceElement *
MonitoredPersistenceElement::getInner()
{
    return inner;
}

void
MonitoredPersistenceElement::setValueCapture(bool valueCapture)
{
    this->valueCapture = valueCapture;
}

void
MonitoredPersistenceElement::setPositionQueryCapture(bool positionQueryCapture)
{
    this->positionQueryCapture = positionQueryCapture;
}

//= Reporting ===============================================================

int
MonitoredPersistenceElement::parentLabelId() const
{
    return openLabels == nullptr ? -1 : openLabels->label->getId();
}

long
MonitoredPersistenceElement::innerPosition(long estimate)
{
    long offset = 0;

    return inner->position(&offset) == PERSISTENCE_OK ? offset : estimate;
}

void
MonitoredPersistenceElement::report(PersistenceOperation operation, PersistenceDataType dataType,
                                    PersistenceByteOrder byteOrder, long start, long width, const java::String &value)
{
    PersistenceEvent event;

    currentPosition = start + width;
    event.sequence = nextSequence++;
    event.operation = operation;
    event.dataType = dataType;
    event.byteOrder = byteOrder;
    event.offset = start;
    event.length = width;
    event.hasValue = valueCapture && (operation == PERSISTENCE_OP_READ ||
                                      operation == PERSISTENCE_OP_WRITE);
    if ( event.hasValue ) {
        event.value = shortText(value);
    }
    event.parentLabelId = parentLabelId();
    sink->accept(event);
}

int
MonitoredPersistenceElement::reportFailure(int status, PersistenceDataType dataType, PersistenceByteOrder byteOrder,
                                           long start)
{
    PersistenceEvent event;

    currentPosition = innerPosition(start);
    event.sequence = nextSequence++;
    event.operation = PERSISTENCE_OP_ERROR;
    event.dataType = dataType;
    event.byteOrder = byteOrder;
    event.offset = start;
    event.length = currentPosition > start ? currentPosition - start : 0;
    event.parentLabelId = parentLabelId();
    event.hasError = true;
    event.error = statusName(status);
    sink->accept(event);
    return status;
}

int
MonitoredPersistenceElement::readText(int status, PersistenceDataType dataType, long start, java::String *text)
{
    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, dataType, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_READ, dataType, PERSISTENCE_NOT_APPLICABLE, start, innerPosition(start) - start,
           valueCapture ? *text : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeText(int status, PersistenceDataType dataType, long start, const char *text)
{
    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, dataType, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_WRITE, dataType, PERSISTENCE_NOT_APPLICABLE, start,
           (long)(text == nullptr ? 0 : strlen(text)) + 1, java::String(text == nullptr ? "" : text));
    return status;
}

//= Position ================================================================

bool
MonitoredPersistenceElement::isSeekable()
{
    return inner->isSeekable();
}

int
MonitoredPersistenceElement::position(long *offset)
{
    PersistenceEvent event;

    if ( offset == nullptr ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( positionQueryCapture ) {
        event.sequence = nextSequence++;
        event.operation = PERSISTENCE_OP_SEEK;
        event.offset = currentPosition;
        event.targetOffset = currentPosition;
        event.parentLabelId = parentLabelId();
        sink->accept(event);
    }
    *offset = currentPosition;
    return PERSISTENCE_OK;
}

int
MonitoredPersistenceElement::seek(long offset)
{
    long start = currentPosition;
    int status = inner->seek(offset);
    PersistenceEvent event;

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start);
    }
    currentPosition = offset;
    event.sequence = nextSequence++;
    event.operation = PERSISTENCE_OP_SEEK;
    event.offset = start;
    event.targetOffset = offset;
    event.parentLabelId = parentLabelId();
    sink->accept(event);
    return status;
}

int
MonitoredPersistenceElement::skip(long count)
{
    long start = currentPosition;
    int status = inner->skip(count);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_SKIP, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start, count, java::String());
    return status;
}

int
MonitoredPersistenceElement::length(long *size)
{
    return inner->length(size);
}

//= Reads ===================================================================

int
MonitoredPersistenceElement::readInt8(int *value)
{
    long start = currentPosition;
    int status = inner->readInt8(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT8, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT8, PERSISTENCE_NOT_APPLICABLE, start, 1,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readUInt8(int *value)
{
    long start = currentPosition;
    int status = inner->readUInt8(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT8, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT8, PERSISTENCE_NOT_APPLICABLE, start, 1,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readInt16LE(int *value)
{
    long start = currentPosition;
    int status = inner->readInt16LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT16, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT16, PERSISTENCE_LITTLE_ENDIAN, start, 2,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readInt16BE(int *value)
{
    long start = currentPosition;
    int status = inner->readInt16BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT16, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT16, PERSISTENCE_BIG_ENDIAN, start, 2,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readUInt16LE(int *value)
{
    long start = currentPosition;
    int status = inner->readUInt16LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT16, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT16, PERSISTENCE_LITTLE_ENDIAN, start, 2,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readUInt16BE(int *value)
{
    long start = currentPosition;
    int status = inner->readUInt16BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT16, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT16, PERSISTENCE_BIG_ENDIAN, start, 2,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readInt32LE(int *value)
{
    long start = currentPosition;
    int status = inner->readInt32LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readInt32BE(int *value)
{
    long start = currentPosition;
    int status = inner->readInt32BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readUInt32LE(unsigned int *value)
{
    long start = currentPosition;
    int status = inner->readUInt32LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readUInt32BE(unsigned int *value)
{
    long start = currentPosition;
    int status = inner->readUInt32BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_UINT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_UINT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readInt64LE(long long *value)
{
    long start = currentPosition;
    int status = inner->readInt64LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT64, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT64, PERSISTENCE_LITTLE_ENDIAN, start, 8,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readInt64BE(long long *value)
{
    long start = currentPosition;
    int status = inner->readInt64BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT64, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_INT64, PERSISTENCE_BIG_ENDIAN, start, 8,
           valueCapture ? java::String::valueOf(*value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readFloat32LE(float *value)
{
    long start = currentPosition;
    int status = inner->readFloat32LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           valueCapture ? numberText(*value, 9) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readFloat32BE(float *value)
{
    long start = currentPosition;
    int status = inner->readFloat32BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           valueCapture ? numberText(*value, 9) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readFloat64LE(double *value)
{
    long start = currentPosition;
    int status = inner->readFloat64LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT64, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT64, PERSISTENCE_LITTLE_ENDIAN, start, 8,
           valueCapture ? numberText(*value, 17) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readFloat64BE(double *value)
{
    long start = currentPosition;
    int status = inner->readFloat64BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT64, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FLOAT64, PERSISTENCE_BIG_ENDIAN, start, 8,
           valueCapture ? numberText(*value, 17) : java::String());
    return status;
}

int
MonitoredPersistenceElement::readBoolean(bool *value)
{
    long start = currentPosition;
    int status = inner->readBoolean(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_BOOLEAN, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_BOOLEAN, PERSISTENCE_NOT_APPLICABLE, start, 1,
           valueCapture ? java::String(*value ? "true" : "false") : java::String());
    return status;
}

int
MonitoredPersistenceElement::readBytes(unsigned char *buffer, int offset, int count)
{
    long start = currentPosition;
    int status = inner->readBytes(buffer, offset, count);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start, count, java::String());
    return status;
}

int
MonitoredPersistenceElement::readFixedSizeAsciiString(int size, java::String *text)
{
    long start = currentPosition;
    int status = inner->readFixedSizeAsciiString(size, text);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FIXED_ASCII_STRING, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_READ, PERSISTENCE_FIXED_ASCII_STRING, PERSISTENCE_NOT_APPLICABLE, start,
           size > 0 ? size : 0, valueCapture ? *text : java::String());
    return status;
}

int
MonitoredPersistenceElement::readAsciiString(java::String *text)
{
    long start = currentPosition;

    return readText(inner->readAsciiString(text), PERSISTENCE_ASCII_STRING, start, text);
}

int
MonitoredPersistenceElement::readUtf8String(java::String *text)
{
    long start = currentPosition;

    return readText(inner->readUtf8String(text), PERSISTENCE_UTF8_STRING, start, text);
}

int
MonitoredPersistenceElement::readAsciiLine(java::String *text)
{
    long start = currentPosition;

    return readText(inner->readAsciiLine(text), PERSISTENCE_ASCII_LINE, start, text);
}

int
MonitoredPersistenceElement::readUtf8Line(java::String *text)
{
    long start = currentPosition;

    return readText(inner->readUtf8Line(text), PERSISTENCE_UTF8_LINE, start, text);
}

int
MonitoredPersistenceElement::readAsciiToken(const unsigned char *separators, int separatorsLength, java::String *text)
{
    long start = currentPosition;

    return readText(inner->readAsciiToken(separators, separatorsLength, text), PERSISTENCE_ASCII_TOKEN, start,
                    text);
}

//= Writes ==================================================================

int
MonitoredPersistenceElement::writeInt8(int value)
{
    long start = currentPosition;
    int status = inner->writeInt8(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT8, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT8, PERSISTENCE_NOT_APPLICABLE, start, 1,
           valueCapture ? java::String::valueOf(value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeInt16LE(int value)
{
    long start = currentPosition;
    int status = inner->writeInt16LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT16, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT16, PERSISTENCE_LITTLE_ENDIAN, start, 2,
           valueCapture ? java::String::valueOf(value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeInt16BE(int value)
{
    long start = currentPosition;
    int status = inner->writeInt16BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT16, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT16, PERSISTENCE_BIG_ENDIAN, start, 2,
           valueCapture ? java::String::valueOf(value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeInt32LE(int value)
{
    long start = currentPosition;
    int status = inner->writeInt32LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           valueCapture ? java::String::valueOf(value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeInt32BE(int value)
{
    long start = currentPosition;
    int status = inner->writeInt32BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           valueCapture ? java::String::valueOf(value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeInt64LE(long long value)
{
    long start = currentPosition;
    int status = inner->writeInt64LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT64, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT64, PERSISTENCE_LITTLE_ENDIAN, start, 8,
           valueCapture ? java::String::valueOf(value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeInt64BE(long long value)
{
    long start = currentPosition;
    int status = inner->writeInt64BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_INT64, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_INT64, PERSISTENCE_BIG_ENDIAN, start, 8,
           valueCapture ? java::String::valueOf(value) : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeFloat32LE(float value)
{
    long start = currentPosition;
    int status = inner->writeFloat32LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT32, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_FLOAT32, PERSISTENCE_LITTLE_ENDIAN, start, 4,
           valueCapture ? numberText(value, 9) : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeFloat32BE(float value)
{
    long start = currentPosition;
    int status = inner->writeFloat32BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT32, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_FLOAT32, PERSISTENCE_BIG_ENDIAN, start, 4,
           valueCapture ? numberText(value, 9) : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeFloat64LE(double value)
{
    long start = currentPosition;
    int status = inner->writeFloat64LE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT64, PERSISTENCE_LITTLE_ENDIAN, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_FLOAT64, PERSISTENCE_LITTLE_ENDIAN, start, 8,
           valueCapture ? numberText(value, 17) : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeFloat64BE(double value)
{
    long start = currentPosition;
    int status = inner->writeFloat64BE(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_FLOAT64, PERSISTENCE_BIG_ENDIAN, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_FLOAT64, PERSISTENCE_BIG_ENDIAN, start, 8,
           valueCapture ? numberText(value, 17) : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeBoolean(bool value)
{
    long start = currentPosition;
    int status = inner->writeBoolean(value);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_BOOLEAN, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_BOOLEAN, PERSISTENCE_NOT_APPLICABLE, start, 1,
           valueCapture ? java::String(value ? "true" : "false") : java::String());
    return status;
}

int
MonitoredPersistenceElement::writeBytes(const unsigned char *buffer, int offset, int count)
{
    long start = currentPosition;
    int status = inner->writeBytes(buffer, offset, count);

    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_WRITE, PERSISTENCE_BYTES, PERSISTENCE_NOT_APPLICABLE, start, count, java::String());
    return status;
}

int
MonitoredPersistenceElement::writeAsciiString(const char *text)
{
    long start = currentPosition;

    return writeText(inner->writeAsciiString(text), PERSISTENCE_ASCII_STRING, start, text);
}

int
MonitoredPersistenceElement::writeUtf8String(const char *text)
{
    long start = currentPosition;

    return writeText(inner->writeUtf8String(text), PERSISTENCE_UTF8_STRING, start, text);
}

int
MonitoredPersistenceElement::writeAsciiLine(const char *text)
{
    long start = currentPosition;

    return writeText(inner->writeAsciiLine(text), PERSISTENCE_ASCII_LINE, start, text);
}

int
MonitoredPersistenceElement::writeUtf8Line(const char *text)
{
    long start = currentPosition;

    return writeText(inner->writeUtf8Line(text), PERSISTENCE_UTF8_LINE, start, text);
}

int
MonitoredPersistenceElement::flush()
{
    return inner->flush();
}

//= Labels ==================================================================

PersistenceLabel *
MonitoredPersistenceElement::startLabel(const char *typeName, const char *name)
{
    PersistenceLabel *label = new PersistenceLabel(this, nextLabelId++, typeName, name);
    MonitoredPersistenceOpenLabel *open = new MonitoredPersistenceOpenLabel;
    PersistenceEvent event;

    event.sequence = nextSequence++;
    event.operation = PERSISTENCE_OP_LABEL_START;
    event.offset = currentPosition;
    event.labelId = label->getId();
    event.parentLabelId = parentLabelId();
    event.labelType = label->getTypeName();
    event.labelName = label->getName();
    sink->accept(event);
    open->label = label;
    open->inner = inner->startLabel(label->getTypeName(), label->getName());
    open->start = currentPosition;
    open->below = openLabels;
    openLabels = open;
    return label;
}

/// Reports the end of the label on top of the stack, and takes it out
void
MonitoredPersistenceElement::reportLabelEnd(MonitoredPersistenceOpenLabel *open, const char *error)
{
    PersistenceEvent event;

    openLabels = open->below;
    event.sequence = nextSequence++;
    event.operation = PERSISTENCE_OP_LABEL_END;
    event.offset = open->start;
    event.length = currentPosition - open->start;
    event.labelId = open->label->getId();
    event.parentLabelId = parentLabelId();
    event.labelType = open->label->getTypeName();
    event.labelName = open->label->getName();
    event.hasValue = open->label->getText().length() > 0;
    event.value = open->label->getText();
    if ( error != nullptr ) {
        event.hasError = true;
        event.error = error;
    }
    sink->accept(event);
}

void
MonitoredPersistenceElement::endLabel(PersistenceLabel *label)
{
    MonitoredPersistenceOpenLabel *open;
    MonitoredPersistenceOpenLabel *top;

    for ( open = openLabels; open != nullptr && open->label != label; open = open->below ) {
    }
    if ( open == nullptr ) {
        return;
    }
    do {
        top = openLabels;
        reportLabelEnd(top, top == open ? (const char *)nullptr : IMPLICITLY_CLOSED);
        if ( top == open ) {
            inner->endLabel(top->inner);
        }
        delete top->label;
        delete top;
    } while ( top != open );
}

int
MonitoredPersistenceElement::close()
{
    long start = currentPosition;
    int status;

    while ( openLabels != nullptr ) {
        MonitoredPersistenceOpenLabel *top = openLabels;
        reportLabelEnd(top, IMPLICITLY_CLOSED);
        inner->endLabel(top->inner);
        delete top->label;
        delete top;
    }
    status = inner->close();
    if ( status != PERSISTENCE_OK ) {
        return reportFailure(status, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start);
    }
    report(PERSISTENCE_OP_CLOSE, PERSISTENCE_NONE, PERSISTENCE_NOT_APPLICABLE, start, 0, java::String());
    return status;
}
