#ifndef __OBJECT_MAPPER__
#define __OBJECT_MAPPER__

#include "java/io/InputStream.h"
#include "java/lang/String.h"
#include "jackson/databind/JsonNode.h"

namespace jackson {
namespace databind {

/**
Emulation of Jackson's `com.fasterxml.jackson.databind.ObjectMapper`, with
its default features: the reading of the tree of a JSON document (RFC 8259,
without comments, single quotes, unquoted names, trailing commas or leading
zeros).

C++ port note: it does not follow Jackson's model of exceptions. A content
that is not JSON reads as the missing node, and `getReadProblem` tells why
(Jackson throws a `JsonProcessingException`), so that the same class can be
used where there are no exceptions (Turbo C++ 3.0).
*/
class ObjectMapper {
public:
    ObjectMapper();

    /**
    @return the tree of the first JSON value of the content (what follows it
    is not read, as Jackson does by default), or the missing node if the
    content is empty, blank or not a JSON value (see `getReadProblem`)
    */
    JsonNode readTree(const java::String& content);

    /**
    As `readTree(String)`, with the content of the stream (that is not
    closed).
    */
    JsonNode readTree(java::InputStream* source);

    /**
    @return why the content of the last `readTree` is not JSON, as "<problem>
    at offset <n>", or an empty text if it was read (or nothing was read yet)
    */
    const java::String& getReadProblem() const;

private:
    java::String readProblem_;
};

}
}

#endif
