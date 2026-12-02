#include "java/util/regex/Matcher.h"
#include "java/util/regex/Pattern.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"

namespace java {
namespace util {
namespace regex {

/**
Appends the POSIX bracket expression contents for a Java class escape
(`\\s`, `\\d`, `\\w`), or returns false if `escape` is not one of them.
*/
static bool
appendClassContents(char escape, java::StringBuilder &out)
{
    switch ( escape ) {
      case 's':
        out.append("[:space:]");
        return true;
      case 'd':
        out.append("0-9");
        return true;
      case 'w':
        out.append("[:alnum:]_");
        return true;
      default:
        return false;
    }
}

/**
Translates a Java expression to POSIX extended syntax.
@param javaRegex expression in Java syntax
@param out POSIX expression
@param posixGroupOfJavaGroup receives the POSIX group of each Java
capturing group (index 0 is the whole match)
*/
static void
translate(const char *javaRegex, java::StringBuilder &out,
          java::ArrayList<int> &posixGroupOfJavaGroup)
{
    int posixGroups = 0;
    posixGroupOfJavaGroup.clear();
    posixGroupOfJavaGroup.add(0);

    for ( int i = 0; javaRegex[i] != '\0'; i++ ) {
        char c = javaRegex[i];
        if ( c == '\\' && javaRegex[i + 1] != '\0' ) {
            char next = javaRegex[++i];
            java::StringBuilder contents;
            if ( appendClassContents(next, contents) ) {
                out.append("[").append(contents.toString()).append("]");
            }
            else if ( next == 'S' || next == 'D' || next == 'W' ) {
                appendClassContents((char)(next - 'A' + 'a'), contents);
                out.append("[^").append(contents.toString()).append("]");
            }
            else if ( next == 'n' ) {
                out.append('\n');
            }
            else if ( next == 't' ) {
                out.append('\t');
            }
            else if ( next == 'r' ) {
                out.append('\r');
            }
            else {
                out.append('\\');
                out.append(next);
            }
        }
        else if ( c == '[' ) {
            // Bracket expression: POSIX takes backslashes literally
            out.append('[');
            i++;
            if ( javaRegex[i] == '^' ) {
                out.append('^');
                i++;
            }
            bool first = true;
            for ( ; javaRegex[i] != '\0' && (first || javaRegex[i] != ']');
                  i++ ) {
                first = false;
                char member = javaRegex[i];
                if ( member == '\\' && javaRegex[i + 1] != '\0' ) {
                    char next = javaRegex[++i];
                    if ( !appendClassContents(next, out) ) {
                        if ( next == 'n' ) {
                            out.append('\n');
                        }
                        else if ( next == 't' ) {
                            out.append('\t');
                        }
                        else if ( next == 'r' ) {
                            out.append('\r');
                        }
                        else {
                            out.append(next);
                        }
                    }
                }
                else {
                    out.append(member);
                }
            }
            out.append(']');
            if ( javaRegex[i] == '\0' ) {
                break;
            }
        }
        else if ( c == '(' ) {
            posixGroups++;
            if ( javaRegex[i + 1] == '?' && javaRegex[i + 2] == ':' ) {
                i += 2;
            }
            else {
                posixGroupOfJavaGroup.add(posixGroups);
            }
            out.append('(');
        }
        else {
            out.append(c);
        }
    }
}


//= _CompiledExpression ====================================================

_CompiledExpression::_CompiledExpression(const char *javaRegex) :
    references(1), expression(), posixGroupOfJavaGroup()
{
    java::StringBuilder posixRegex;
    translate(javaRegex, posixRegex, posixGroupOfJavaGroup);
    int status = regcomp(&expression, posixRegex.toString().c_str(),
                         REG_EXTENDED);
    if ( status != 0 ) {
        char message[256];
        regerror(status, &expression, message, sizeof(message));
        regfree(&expression);
        throw java::IllegalArgumentException(
            java::String("Invalid regular expression: ") + message);
    }
}

_CompiledExpression::~_CompiledExpression()
{
    regfree(&expression);
}

void
_CompiledExpression::retain()
{
    references.incrementAndGet();
}

void
_CompiledExpression::release()
{
    if ( references.decrementAndGet() == 0 ) {
        delete this;
    }
}

//= Pattern ===============================================================

Pattern::Pattern(const java::String &regex) :
    patternText(regex),
    expression(new _CompiledExpression(regex.c_str()))
{
}

Pattern::Pattern(const Pattern &other) :
    patternText(other.patternText), expression(other.expression)
{
    expression->retain();
}

Pattern &
Pattern::operator=(const Pattern &other)
{
    if ( expression != other.expression ) {
        other.expression->retain();
        expression->release();
        expression = other.expression;
    }
    patternText = other.patternText;
    return *this;
}

Pattern::~Pattern()
{
    expression->release();
}

Pattern
Pattern::compile(const java::String &regex)
{
    return Pattern(regex);
}

java::String
Pattern::quote(const java::String &text)
{
    static const char *special = "\\^$.|?*+()[]{}";
    java::StringBuilder quoted;
    const char *source = text.c_str();

    for ( int i = 0; source[i] != '\0'; i++ ) {
        for ( const char *s = special; *s != '\0'; s++ ) {
            if ( *s == source[i] ) {
                quoted.append('\\');
                break;
            }
        }
        quoted.append(source[i]);
    }
    return quoted.toString();
}

Matcher
Pattern::matcher(const java::String &input) const
{
    // A matcher over the compiled expression of this pattern
    class PatternMatcher : public Matcher {
      public:
        PatternMatcher(_CompiledExpression *compiled, const java::String &text) :
            Matcher(compiled, text)
        {
        }
    };
    return PatternMatcher(expression, input);
}

const java::String &
Pattern::pattern() const
{
    return patternText;
}

//= Matcher ===============================================================

Matcher::Matcher(_CompiledExpression *expression,
                 const java::String &input) :
    expression(expression), input(input), match(), searchFrom(0),
    matched(false)
{
    expression->retain();
    regmatch_t empty;
    empty.rm_so = -1;
    empty.rm_eo = -1;
    for ( size_t i = 0; i < expression->expression.re_nsub + 1; i++ ) {
        match.add(empty);
    }
}

Matcher::Matcher(const Matcher &other) :
    expression(other.expression), input(other.input), match(other.match),
    searchFrom(other.searchFrom), matched(other.matched)
{
    expression->retain();
}

Matcher &
Matcher::operator=(const Matcher &other)
{
    if ( expression != other.expression ) {
        other.expression->retain();
        expression->release();
        expression = other.expression;
    }
    input = other.input;
    match = other.match;
    searchFrom = other.searchFrom;
    matched = other.matched;
    return *this;
}

Matcher::~Matcher()
{
    expression->release();
}

bool
Matcher::find()
{
    if ( searchFrom > (size_t)input.length() ) {
        matched = false;
        return false;
    }
    int flags = searchFrom > 0 ? REG_NOTBOL : 0;
    matched = regexec(&expression->expression, input.c_str() + searchFrom,
                      (size_t)match.size(), match.isEmpty() ? nullptr : &match.get(0), flags) == 0;
    if ( !matched ) {
        searchFrom = (size_t)input.length() + 1;
        return false;
    }
    // Offsets are relative to the start of the search
    for ( long i = 0; i < match.size(); i++ ) {
        if ( match.get(i).rm_so >= 0 ) {
            match.get(i).rm_so += (regoff_t)searchFrom;
            match.get(i).rm_eo += (regoff_t)searchFrom;
        }
    }
    size_t matchStart = (size_t)match.get(0).rm_so;
    size_t matchEnd = (size_t)match.get(0).rm_eo;
    // An empty match advances one character, as Java does
    searchFrom = matchEnd > matchStart ? matchEnd : matchEnd + 1;
    return true;
}

bool
Matcher::matches()
{
    searchFrom = (size_t)input.length() + 1;
    matched = regexec(&expression->expression, input.c_str(), match.size(),
                      match.isEmpty() ? nullptr : &match.get(0), 0) == 0 &&
        match.get(0).rm_so == 0 && match.get(0).rm_eo == (regoff_t)input.length();
    return matched;
}

java::String
Matcher::group(int group) const
{
    if ( !matched ) {
        throw java::IllegalStateException("No match found");
    }
    if ( group < 0 || group > groupCount() ) {
        throw java::IndexOutOfBoundsException(java::String("No group ") + java::String::valueOf(group));
    }
    const regmatch_t &part = match.get(expression->posixGroupOfJavaGroup.get(group));
    if ( part.rm_so < 0 ) {
        return java::String("");
    }
    return input.substring((int)part.rm_so, (int)part.rm_eo);
}

java::String
Matcher::group() const
{
    return group(0);
}

int
Matcher::groupCount() const
{
    return ((int)(expression->posixGroupOfJavaGroup.size())) - 1;
}

int
Matcher::start() const
{
    if ( !matched ) {
        throw java::IllegalStateException("No match found");
    }
    return (int)match.get(0).rm_so;
}

int
Matcher::end() const
{
    if ( !matched ) {
        throw java::IllegalStateException("No match found");
    }
    return (int)match.get(0).rm_eo;
}

}
}
}
