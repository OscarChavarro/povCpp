#include "java/util/ArrayList.txx"
#include "java/util/StringTokenizer.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjLines.h"

java::ArrayList<java::String> _ReaderObjLines::tokens(const java::String& line)
{
    java::ArrayList<java::String> tokens;
    java::StringTokenizer tokenizer(line);
    while ( tokenizer.hasMoreTokens() ) {
        tokens.add(tokenizer.nextToken());
    }
    return tokens;
}

java::String _ReaderObjLines::token(const java::ArrayList<java::String>& tokens, int at,
                                    const java::String& line)
{
    if ( at >= tokens.size() ) {
        throw malformed(line);
    }
    return tokens.get(at);
}

java::IOException _ReaderObjLines::malformed(const java::String& line)
{
    return java::IOException(java::String("OBJ line \"") + line + "\" is malformed");
}
