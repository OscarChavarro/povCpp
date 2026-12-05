#ifndef __JSON_PROCESSING_EXCEPTION__
#define __JSON_PROCESSING_EXCEPTION__

#include "java/io/IOException.h"

namespace jackson {
namespace core {

/**
Emulation of Jackson's `com.fasterxml.jackson.core.JsonProcessingException`,
the error of a text that is not a JSON document. As in Jackson, it is an
`IOException`.

C++ port note: `ObjectMapper` does not throw it (see its
`getReadProblem`); the classes whose Java version lets it pass, as
`GuiPersistence`, throw it themselves.
*/
class JsonProcessingException : public java::IOException {
  public:
    explicit JsonProcessingException(const java::String &message) :
        java::IOException(message) {}
    virtual ~JsonProcessingException() {}
};

}
}

#endif
