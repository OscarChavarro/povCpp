#include <cstdlib>
#include <cstring>

#include "java/lang/StringBuilder.h"
#include "jackson/databind/ObjectMapper.h"

namespace jackson {
namespace databind {

namespace {

/**
Recursive descent reader of a JSON value (RFC 8259).

It does not throw: its first problem is kept, and the rest of the text is
skipped, so that every loop ends and the value read is discarded.
*/
class JsonParser {
public:
    JsonParser(const char* text, long length) :
        text_(text), length_(length), position_(0) {}

    /**
    @return the first value of the text, or the missing node if it is blank
    or it is not JSON (then `getProblem` tells why)
    */
    JsonNode parse() {
        skipBlanks();
        if ( position_ >= length_ ) {
            return JsonNode::missingNode();
        }
        JsonNode value = parseValue();
        if ( !problem_.isEmpty() ) {
            return JsonNode::missingNode();
        }
        return value;
    }

    /**
    @return the first problem found, "<problem> at offset <n>", or an empty
    text if the text was read
    */
    const java::String& getProblem() const {
        return problem_;
    }

private:
    const char* text_;
    long length_;
    long position_;
    java::String problem_;

    bool failed() const {
        return !problem_.isEmpty();
    }

    void fail(const char* problem) {
        if ( failed() ) {
            return;
        }
        java::StringBuilder message;
        message.append(problem).append(" at offset ").append(position_);
        problem_ = message.toString();
        position_ = length_;
    }

    void skipBlanks() {
        while ( position_ < length_ &&
                (text_[position_] == ' ' || text_[position_] == '\t' ||
                 text_[position_] == '\n' || text_[position_] == '\r') ) {
            position_++;
        }
    }

    bool consume(char expected) {
        skipBlanks();
        if ( position_ < length_ && text_[position_] == expected ) {
            position_++;
            return true;
        }
        return false;
    }

    bool expect(char expected) {
        if ( !consume(expected) ) {
            java::StringBuilder problem;
            problem.append("expected '").append(expected).append("'");
            fail(problem.toString().c_str());
            return false;
        }
        return true;
    }

    bool consumeWord(const char* word) {
        long length = static_cast<long>(std::strlen(word));
        if ( position_ + length <= length_ &&
             std::strncmp(text_ + position_, word, length) == 0 ) {
            position_ += length;
            return true;
        }
        return false;
    }

    bool isDigit(long position) const {
        return position < length_ &&
            text_[position] >= '0' && text_[position] <= '9';
    }

    static void appendUtf8(java::StringBuilder& out, unsigned long code) {
        if ( code < 0x80 ) {
            out.append(static_cast<char>(code));
        }
        else if ( code < 0x800 ) {
            out.append(static_cast<char>(0xC0 | (code >> 6)));
            out.append(static_cast<char>(0x80 | (code & 0x3F)));
        }
        else if ( code < 0x10000 ) {
            out.append(static_cast<char>(0xE0 | (code >> 12)));
            out.append(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
            out.append(static_cast<char>(0x80 | (code & 0x3F)));
        }
        else {
            out.append(static_cast<char>(0xF0 | (code >> 18)));
            out.append(static_cast<char>(0x80 | ((code >> 12) & 0x3F)));
            out.append(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
            out.append(static_cast<char>(0x80 | (code & 0x3F)));
        }
    }

    unsigned long readHex4() {
        unsigned long code = 0;
        for ( int i = 0; i < 4; i++ ) {
            if ( position_ >= length_ ) {
                fail("truncated unicode escape");
                return 0;
            }
            char c = text_[position_++];
            int digit;
            if ( c >= '0' && c <= '9' ) {
                digit = c - '0';
            }
            else if ( c >= 'a' && c <= 'f' ) {
                digit = c - 'a' + 10;
            }
            else if ( c >= 'A' && c <= 'F' ) {
                digit = c - 'A' + 10;
            }
            else {
                fail("bad unicode escape");
                return 0;
            }
            code = code * 16 + static_cast<unsigned long>(digit);
        }
        return code;
    }

    java::String parseString() {
        java::StringBuilder out;
        if ( !expect('"') ) {
            return out.toString();
        }
        while ( true ) {
            if ( position_ >= length_ ) {
                fail("unterminated string");
                return out.toString();
            }
            char c = text_[position_++];
            if ( c == '"' ) {
                return out.toString();
            }
            if ( static_cast<unsigned char>(c) < 0x20 ) {
                fail("control character in a string");
                return out.toString();
            }
            if ( c != '\\' ) {
                out.append(c);
                continue;
            }
            if ( position_ >= length_ ) {
                fail("unterminated string");
                return out.toString();
            }
            char escape = text_[position_++];
            switch ( escape ) {
              case '"': out.append('"'); break;
              case '\\': out.append('\\'); break;
              case '/': out.append('/'); break;
              case 'b': out.append('\b'); break;
              case 'f': out.append('\f'); break;
              case 'n': out.append('\n'); break;
              case 'r': out.append('\r'); break;
              case 't': out.append('\t'); break;
              case 'u': {
                unsigned long code = readHex4();
                // Surrogate pair
                if ( code >= 0xD800 && code <= 0xDBFF && consumeWord("\\u") ) {
                    unsigned long low = readHex4();
                    code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                }
                appendUtf8(out, code);
                break;
              }
              default:
                fail("bad escape");
                return out.toString();
            }
        }
    }

    /**
    A number: an optional minus, an integer part without leading zeros, and
    optional decimal part and exponent.
    */
    JsonNode parseNumber() {
        long start = position_;
        if ( position_ < length_ && text_[position_] == '-' ) {
            position_++;
        }
        if ( !isDigit(position_) ) {
            fail("unexpected character");
            return JsonNode::missingNode();
        }
        if ( text_[position_] == '0' && isDigit(position_ + 1) ) {
            fail("leading zero in a number");
            return JsonNode::missingNode();
        }
        while ( isDigit(position_) ) {
            position_++;
        }
        bool integral = true;
        if ( position_ < length_ && text_[position_] == '.' ) {
            integral = false;
            position_++;
            if ( !isDigit(position_) ) {
                fail("missing digits after the decimal point");
                return JsonNode::missingNode();
            }
            while ( isDigit(position_) ) {
                position_++;
            }
        }
        if ( position_ < length_ &&
             (text_[position_] == 'e' || text_[position_] == 'E') ) {
            integral = false;
            position_++;
            if ( position_ < length_ &&
                 (text_[position_] == '+' || text_[position_] == '-') ) {
                position_++;
            }
            if ( !isDigit(position_) ) {
                fail("missing digits in the exponent");
                return JsonNode::missingNode();
            }
            while ( isDigit(position_) ) {
                position_++;
            }
        }
        if ( integral ) {
            return JsonNode::newIntegralNumber(
                std::strtol(text_ + start, nullptr, 10));
        }
        return JsonNode::newNumber(std::strtod(text_ + start, nullptr));
    }

    JsonNode parseValue() {
        skipBlanks();
        if ( position_ >= length_ ) {
            fail("unexpected end");
            return JsonNode::missingNode();
        }
        char c = text_[position_];
        if ( c == '{' ) {
            position_++;
            JsonNode object = JsonNode::newObject();
            if ( consume('}') ) {
                return object;
            }
            do {
                skipBlanks();
                java::String name = parseString();
                expect(':');
                object.put(name, parseValue());
            } while ( consume(',') );
            expect('}');
            return object;
        }
        if ( c == '[' ) {
            position_++;
            JsonNode array = JsonNode::newArray();
            if ( consume(']') ) {
                return array;
            }
            do {
                array.add(parseValue());
            } while ( consume(',') );
            expect(']');
            return array;
        }
        if ( c == '"' ) {
            return JsonNode::newString(parseString());
        }
        if ( consumeWord("true") ) {
            return JsonNode::newBoolean(true);
        }
        if ( consumeWord("false") ) {
            return JsonNode::newBoolean(false);
        }
        if ( consumeWord("null") ) {
            return JsonNode::newNull();
        }
        return parseNumber();
    }
};

}

ObjectMapper::ObjectMapper() : readProblem_("") {}

JsonNode ObjectMapper::readTree(const java::String& content) {
    JsonParser parser(content.c_str(), content.length());
    JsonNode root = parser.parse();
    readProblem_ = parser.getProblem();
    return root;
}

JsonNode ObjectMapper::readTree(java::InputStream* source) {
    java::StringBuilder content;
    unsigned char buffer[4096];
    int count;
    while ( (count = source->read(buffer, 0, sizeof(buffer))) > 0 ) {
        content.append(reinterpret_cast<const char*>(buffer), 0, count);
    }
    return readTree(content.toString());
}

const java::String& ObjectMapper::getReadProblem() const {
    return readProblem_;
}

}
}
