#ifndef __READER_OBJ_LINES__
#define __READER_OBJ_LINES__

#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/** The tokens of the lines of OBJ and MTL files. */
class _ReaderObjLines {
  public:
    static java::ArrayList<java::String> tokens(const java::String& line);

    /**
    The token at the place of the line.
    @throws java::IOException when the line has no token there
    */
    static java::String token(const java::ArrayList<java::String>& tokens, int at,
                              const java::String& line);

    static java::IOException malformed(const java::String& line);
};

#endif
