#include <cstdlib>

#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "jackson/databind/JsonNode.h"

namespace jackson {
namespace databind {

namespace {

const java::ArrayList<java::String> NO_FIELD_NAMES;

/**
As Jackson's `NumberInput.parseAsDouble`: the number of a text around its
blanks, or the default value if it is not a number.
*/
double parseAsDouble(const java::String& text, double defaultValue)
{
    java::String trimmed = text.trim();
    if ( trimmed.isEmpty() ) {
        return defaultValue;
    }
    const char* start = trimmed.c_str();
    char* end = nullptr;
    double value = std::strtod(start, &end);
    if ( end != start + trimmed.length() ) {
        return defaultValue;
    }
    return value;
}

}

JsonNode::JsonNode(Type type)
    : type_(type)
    , boolValue_(false)
    , numberValue_(0.0)
    , stringValue_("")
    , children_(nullptr)
    , fieldNames_(nullptr) {
    if ( type_ == ARRAY || type_ == OBJECT ) {
        children_ = new java::ArrayList<JsonNode>();
    }
    if ( type_ == OBJECT ) {
        fieldNames_ = new java::ArrayList<java::String>();
    }
}

JsonNode::JsonNode()
    : type_(NULL_VALUE)
    , boolValue_(false)
    , numberValue_(0.0)
    , stringValue_("")
    , children_(nullptr)
    , fieldNames_(nullptr) {}

JsonNode::JsonNode(const JsonNode& other)
    : type_(NULL_VALUE)
    , boolValue_(false)
    , numberValue_(0.0)
    , stringValue_("")
    , children_(nullptr)
    , fieldNames_(nullptr) {
    copyFrom(other);
}

JsonNode&
JsonNode::operator=(const JsonNode& other) {
    if ( this != &other ) {
        copyFrom(other);
    }
    return *this;
}

JsonNode::~JsonNode() {
    disposeStorage();
}

JsonNode JsonNode::newNull() { return JsonNode(NULL_VALUE); }

JsonNode JsonNode::newBoolean(bool value) {
    JsonNode node(BOOLEAN);
    node.boolValue_ = value;
    return node;
}

JsonNode JsonNode::newNumber(double value) {
    JsonNode node(NUMBER);
    node.numberValue_ = value;
    return node;
}

JsonNode JsonNode::newIntegralNumber(long value) {
    JsonNode node(NUMBER);
    node.numberValue_ = static_cast<double>(value);
    java::StringBuilder digits;
    digits.append(value);
    node.stringValue_ = digits.toString();
    return node;
}

JsonNode JsonNode::newString(const java::String& value) {
    JsonNode node(STRING);
    node.stringValue_ = value;
    return node;
}

JsonNode JsonNode::newArray() { return JsonNode(ARRAY); }
JsonNode JsonNode::newObject() { return JsonNode(OBJECT); }

const JsonNode& JsonNode::missingNode() {
    static const JsonNode missing(MISSING);
    return missing;
}

JsonNode::Type JsonNode::type() const { return type_; }
bool JsonNode::isNull() const { return type_ == NULL_VALUE; }
bool JsonNode::isBoolean() const { return type_ == BOOLEAN; }
bool JsonNode::isNumber() const { return type_ == NUMBER; }
bool JsonNode::isString() const { return type_ == STRING; }
bool JsonNode::isArray() const { return type_ == ARRAY; }
bool JsonNode::isObject() const { return type_ == OBJECT; }
bool JsonNode::isMissingNode() const { return type_ == MISSING; }

bool JsonNode::isIntegralNumber() const {
    return type_ == NUMBER && !stringValue_.isEmpty();
}

bool JsonNode::asBoolean(bool defaultValue) const {
    if ( isBoolean() ) {
        return boolValue_;
    }
    if ( isIntegralNumber() ) {
        return numberValue_ != 0.0;
    }
    if ( isString() ) {
        java::String text = stringValue_.trim();
        if ( text.equals("true") ) {
            return true;
        }
        if ( text.equals("false") ) {
            return false;
        }
    }
    return defaultValue;
}

double JsonNode::asDouble(double defaultValue) const {
    if ( isNumber() ) {
        return numberValue_;
    }
    if ( isBoolean() ) {
        return boolValue_ ? 1.0 : 0.0;
    }
    if ( isString() ) {
        return parseAsDouble(stringValue_, defaultValue);
    }
    return defaultValue;
}

int JsonNode::asInt(int defaultValue) const {
    if ( isNumber() || isBoolean() ) {
        return static_cast<int>(static_cast<long>(asDouble(0.0)));
    }
    if ( isString() ) {
        double value = parseAsDouble(stringValue_, defaultValue);
        return static_cast<int>(value);
    }
    return defaultValue;
}

java::String JsonNode::asText() const {
    java::StringBuilder text;
    switch ( type_ ) {
      case STRING:
        return stringValue_;
      case NUMBER:
        if ( isIntegralNumber() ) {
            return stringValue_;
        }
        text.append(numberValue_);
        return text.toString();
      case BOOLEAN:
        return boolValue_ ? "true" : "false";
      case NULL_VALUE:
        return "null";
      default:
        return "";
    }
}

java::String JsonNode::asText(const java::String& defaultValue) const {
    if ( isNull() || isMissingNode() ) {
        return defaultValue;
    }
    return asText();
}

long JsonNode::size() const {
    if ( children_ == nullptr ) {
        return 0;
    }
    return children_->size();
}

const JsonNode* JsonNode::get(long index) const {
    if ( !isArray() || index < 0 || index >= children_->size() ) {
        return nullptr;
    }
    return &children_->get(index);
}

const JsonNode* JsonNode::get(const java::String& fieldName) const {
    long index = indexOfField(fieldName);
    if ( index < 0 ) {
        return nullptr;
    }
    return &children_->get(index);
}

const JsonNode& JsonNode::path(long index) const {
    const JsonNode* node = get(index);
    return node != nullptr ? *node : missingNode();
}

const JsonNode& JsonNode::path(const java::String& fieldName) const {
    const JsonNode* node = get(fieldName);
    return node != nullptr ? *node : missingNode();
}

java::Iterator<java::String> JsonNode::fieldNames() const {
    if ( fieldNames_ == nullptr ) {
        return NO_FIELD_NAMES.iterator();
    }
    return fieldNames_->iterator();
}

void JsonNode::add(const JsonNode& value) {
    if ( isArray() ) {
        children_->add(value);
    }
}

void JsonNode::put(const java::String& fieldName, const JsonNode& value) {
    if ( !isObject() ) {
        return;
    }
    long index = indexOfField(fieldName);
    if ( index >= 0 ) {
        children_->set(index, value);
        return;
    }
    fieldNames_->add(fieldName);
    children_->add(value);
}

long JsonNode::indexOfField(const java::String& fieldName) const {
    if ( fieldNames_ == nullptr ) {
        return -1;
    }
    for ( long i = 0; i < fieldNames_->size(); i++ ) {
        if ( fieldNames_->get(i).equals(fieldName) ) {
            return i;
        }
    }
    return -1;
}

void
JsonNode::copyFrom(const JsonNode& other) {
    if ( this == &other ) {
        return;
    }
    disposeStorage();
    type_ = other.type_;
    boolValue_ = other.boolValue_;
    numberValue_ = other.numberValue_;
    stringValue_ = other.stringValue_;
    if ( other.children_ != nullptr ) {
        children_ = new java::ArrayList<JsonNode>(*other.children_);
    }
    if ( other.fieldNames_ != nullptr ) {
        fieldNames_ = new java::ArrayList<java::String>(*other.fieldNames_);
    }
}

void
JsonNode::disposeStorage() {
    delete children_;
    children_ = nullptr;
    delete fieldNames_;
    fieldNames_ = nullptr;
}

}
}
