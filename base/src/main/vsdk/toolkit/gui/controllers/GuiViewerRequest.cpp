#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerListener.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequest.h"

const char* const GuiViewerRequest::UNSELECT_ALL_ELEMENTS_REQUESTED =
    "unselectAllElementsRequested";
const char* const GuiViewerRequest::SELECT_ELEMENT_REQUESTED =
    "selectElementRequested";

GuiViewerRequest::GuiViewerRequest(const java::String& request,
                                   const java::String& elementName,
                                   const java::String& type)
    : request(request), elementName(elementName), type(type)
{
}

GuiViewerRequest GuiViewerRequest::unselectAllElementsRequested()
{
    return GuiViewerRequest(UNSELECT_ALL_ELEMENTS_REQUESTED, java::String(),
        java::String());
}

GuiViewerRequest GuiViewerRequest::selectElementRequested(
    const java::String& elementName, const java::String& type)
{
    return GuiViewerRequest(SELECT_ELEMENT_REQUESTED, elementName, type);
}

const java::String& GuiViewerRequest::getRequest() const
{
    return request;
}

const java::String& GuiViewerRequest::getElementName() const
{
    return elementName;
}

const java::String& GuiViewerRequest::getType() const
{
    return type;
}

void GuiViewerRequest::applyTo(GuiViewerListener* listener) const
{
    if ( request.equals(SELECT_ELEMENT_REQUESTED) ) {
        listener->selectElementRequested(elementName, type);
    }
    else {
        listener->unselectAllElementsRequested();
    }
}

java::String GuiViewerRequest::toJson() const
{
    java::String json("{\"request\":");

    GuiViewerCommand::appendText(json, request);
    if ( request.equals(SELECT_ELEMENT_REQUESTED) ) {
        json += ",\"elementName\":";
        GuiViewerCommand::appendText(json, elementName);
        json += ",\"type\":";
        GuiViewerCommand::appendText(json, type);
    }
    json += "}";
    return json;
}

GuiViewerRequest* GuiViewerRequest::fromJson(const java::String& line)
{
    jackson::databind::ObjectMapper mapper;
    jackson::databind::JsonNode root = mapper.readTree(line);

    if ( !mapper.getReadProblem().isEmpty() || !root.isObject() ) {
        return reject(line, "it is not a JSON object");
    }
    const jackson::databind::JsonNode* name = root.get("request");
    if ( name == nullptr || !name->isString() ) {
        return reject(line, "it has no request");
    }
    if ( name->asText().equals(UNSELECT_ALL_ELEMENTS_REQUESTED) ) {
        return new GuiViewerRequest(unselectAllElementsRequested());
    }
    if ( !name->asText().equals(SELECT_ELEMENT_REQUESTED) ) {
        return reject(line, "the request is unknown");
    }
    const jackson::databind::JsonNode* element = root.get("elementName");
    const jackson::databind::JsonNode* elementType = root.get("type");
    if ( element == nullptr || !element->isString() ||
         elementType == nullptr || !elementType->isString() ) {
        return reject(line, "elementName or type is missing");
    }
    return new GuiViewerRequest(selectElementRequested(element->asText(),
        elementType->asText()));
}

GuiViewerRequest* GuiViewerRequest::reject(const java::String& line,
                                           const char* reason)
{
    Logger::reportMessage(java::String(), Logger::WARNING,
        "GuiViewerRequest.fromJson",
        java::String("Ignoring the request line \"") + line + "\": " +
        reason);
    return nullptr;
}

bool GuiViewerRequest::equals(const GuiViewerRequest& other) const
{
    return request.equals(other.request) &&
        elementName.equals(other.elementName) && type.equals(other.type);
}

bool GuiViewerRequest::operator==(const GuiViewerRequest& other) const
{
    return equals(other);
}

java::String GuiViewerRequest::toString() const
{
    return toJson();
}
