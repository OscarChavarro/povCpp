#ifndef __READER__
#define __READER__

namespace java {

/**
C++ port of `java.io.Reader`: a source of characters (0..255).
*/
class Reader {
  public:
    /**
    @return the next character, or -1 at the end of the stream
    */
    virtual int read();

    /**
    Reads up to `length` characters, waiting only for the first one.
    @return the characters read, or -1 at the end of the stream
    */
    virtual int read(char *buffer, int offset, int length) = 0;

    virtual void close() = 0;
    virtual ~Reader();
};

}

#endif
