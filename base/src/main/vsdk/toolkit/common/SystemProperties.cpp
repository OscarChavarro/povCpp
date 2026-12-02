#include <cstring>

#include "java/lang/String.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/common/SystemProperties.h"

void
SystemProperties::setFromArguments(int argc, char* argv[])
{
    for ( int i = 1; i < argc; i++ ) {
        if ( argv[i] == nullptr || std::strncmp(argv[i], "-D", 2) != 0 ) {
            continue;
        }
        java::String definition(argv[i] + 2);
        int equals = definition.indexOf('=');
        if ( equals == -1 ) {
            java::System::setProperty(definition, "true");
        }
        else {
            java::System::setProperty(definition.substring(0, equals),
                                      definition.substring(equals + 1));
        }
    }
}
