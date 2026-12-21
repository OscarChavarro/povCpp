#ifndef __READER_PLY_RECORDS__
#define __READER_PLY_RECORDS__

#include "java/io/InputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyHeader.h"

/**
The values of the element records of a PLY file, which are the same for its
three formats once read: an ASCII record is a line of numbers, and a binary
record is a run of scalars of the types of the header.
*/
class _ReaderPlyRecords {
  public:
    /** A new reader of the records, owned by the caller. */
    static _ReaderPlyRecords* of(const _ReaderPlyHeader& header, java::InputStream& input);

    virtual ~_ReaderPlyRecords();

    /**
    Starts the next record.
    @throws java::IOException when the stream ends before the record
    */
    virtual void begin() = 0;

    /** False when an ASCII record has no values left. */
    virtual bool hasMore() const = 0;

    virtual double readDouble(const java::String& type) = 0;

    virtual int readInt(const java::String& type) = 0;

    virtual void skip(const java::String& type) = 0;

    /** Skips what is left of the record. */
    virtual void skipRest(const _ReaderPlyElement& element) = 0;

    /** Skips a list property, with as many values as the record has. */
    void skipList(const _ReaderPlyProperty& property);
};

class _ReaderPlyAsciiRecords : public _ReaderPlyRecords {
  private:
    java::InputStream& input;
    java::ArrayList<java::String> values;
    int next;

  public:
    explicit _ReaderPlyAsciiRecords(java::InputStream& input);

    void begin() override;
    bool hasMore() const override;
    double readDouble(const java::String& type) override;
    int readInt(const java::String& type) override;
    void skip(const java::String& type) override;
    /** The line of the record is already read. */
    void skipRest(const _ReaderPlyElement& element) override;
};

class _ReaderPlyBinaryRecords : public _ReaderPlyRecords {
  private:
    java::InputStream& input;
    bool bigEndian;

    /** The bytes of a scalar, as an unsigned number in the byte order. */
    unsigned long long read(const java::String& type);

  public:
    _ReaderPlyBinaryRecords(java::InputStream& input, bool bigEndian);

    void begin() override;
    bool hasMore() const override;
    double readDouble(const java::String& type) override;
    /** Java's `(int)` of the value: 0 for NaN, saturated to the int range. */
    int readInt(const java::String& type) override;
    void skip(const java::String& type) override;
    void skipRest(const _ReaderPlyElement& element) override;
};

#endif
