#include <cstdio>

#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"

const char* const GuiViewerCommand::SELECT_ELEMENT = "selectElement";
const char* const GuiViewerCommand::UNSELECT_ALL_ELEMENTS =
    "unselectAllElements";

GuiViewerCommand::GuiViewerCommand()
    : command(UNSELECT_ALL_ELEMENTS), elementName(), type()
{
}

GuiViewerCommand::GuiViewerCommand(const java::String& command,
                                   const java::String& elementName,
                                   const java::String& type)
    : command(command), elementName(elementName), type(type)
{
}

GuiViewerCommand GuiViewerCommand::selectElement(
    const java::String& elementName, const java::String& type)
{
    return GuiViewerCommand(SELECT_ELEMENT, elementName, type);
}

GuiViewerCommand GuiViewerCommand::unselectAllElements()
{
    return GuiViewerCommand(UNSELECT_ALL_ELEMENTS, java::String(),
        java::String());
}

const java::String& GuiViewerCommand::getCommand() const
{
    return command;
}

const java::String& GuiViewerCommand::getElementName() const
{
    return elementName;
}

const java::String& GuiViewerCommand::getType() const
{
    return type;
}

void GuiViewerCommand::applyTo(GuiViewerController* controller) const
{
    if ( command.equals(SELECT_ELEMENT) ) {
        controller->selectElement(elementName, type);
    }
    else {
        controller->unselectAllElements();
    }
}

java::String GuiViewerCommand::toJson() const
{
    java::String json("{\"command\":");

    appendText(json, command);
    if ( command.equals(SELECT_ELEMENT) ) {
        json += ",\"elementName\":";
        appendText(json, elementName);
        json += ",\"type\":";
        appendText(json, type);
    }
    json += "}";
    return json;
}

GuiViewerCommand* GuiViewerCommand::fromJson(const java::String& line)
{
    jackson::databind::ObjectMapper mapper;
    jackson::databind::JsonNode root = mapper.readTree(line);

    if ( !mapper.getReadProblem().isEmpty() || !root.isObject() ) {
        return reject(line, "it is not a JSON object");
    }
    const jackson::databind::JsonNode* name = root.get("command");
    if ( name == nullptr || !name->isString() ) {
        return reject(line, "it has no command");
    }
    if ( name->asText().equals(UNSELECT_ALL_ELEMENTS) ) {
        return new GuiViewerCommand(unselectAllElements());
    }
    if ( !name->asText().equals(SELECT_ELEMENT) ) {
        return reject(line, "the command is unknown");
    }
    const jackson::databind::JsonNode* element = root.get("elementName");
    const jackson::databind::JsonNode* elementType = root.get("type");
    if ( element == nullptr || !element->isString() ||
         elementType == nullptr || !elementType->isString() ) {
        return reject(line, "elementName or type is missing");
    }
    return new GuiViewerCommand(selectElement(element->asText(),
        elementType->asText()));
}

GuiViewerCommand* GuiViewerCommand::reject(const java::String& line,
                                           const char* reason)
{
    Logger::reportMessage(java::String(), Logger::WARNING,
        "GuiViewerCommand.fromJson",
        java::String("Ignoring the command line \"") + line + "\": " +
        reason);
    return nullptr;
}

void GuiViewerCommand::appendText(java::String& json,
                                  const java::String& text)
{
    char escape[8];

    json += '"';
    for ( int i = 0; i < text.length(); i++ ) {
        char c = text.charAt(i);
        switch ( c ) {
          case '"':
            json += "\\\"";
            break;
          case '\\':
            json += "\\\\";
            break;
          case '\n':
            json += "\\n";
            break;
          case '\r':
            json += "\\r";
            break;
          case '\t':
            json += "\\t";
            break;
          default:
            if ( (unsigned char)c < 0x20 ) {
                std::snprintf(escape, sizeof(escape), "\\u%04x",
                    (unsigned int)(unsigned char)c);
                json += escape;
            }
            else {
                json += c;
            }
            break;
        }
    }
    json += '"';
}

bool GuiViewerCommand::equals(const GuiViewerCommand& other) const
{
    return command.equals(other.command) &&
        elementName.equals(other.elementName) && type.equals(other.type);
}

bool GuiViewerCommand::operator==(const GuiViewerCommand& other) const
{
    return equals(other);
}

java::String GuiViewerCommand::toString() const
{
    return toJson();
}
