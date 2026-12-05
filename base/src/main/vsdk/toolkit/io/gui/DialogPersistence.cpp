#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "java/io/InputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetDialogElement.h"
#include "vsdk/toolkit/io/gui/DialogPersistence.h"

using jackson::databind::JsonNode;
using jackson::databind::ObjectMapper;

namespace {


void invalid(const java::String& message)
{
    throw java::IllegalArgumentException(message);
}

/**
@return the text of a non blank string field, or an empty string (null in
Java)
*/
java::String optional(const JsonNode& node, const char* field)
{
    const JsonNode* value = node.get(field);
    if ( value == nullptr || !value->isString() ||
         value->asText().trim().isEmpty() ) {
        return "";
    }
    return value->asText();
}

java::String required(const JsonNode& node, const char* field,
                      const java::String& path)
{
    java::String value = optional(node, field);
    if ( value.isEmpty() ) {
        invalid(path + ": missing " + field);
    }
    return value;
}

bool isOneOf(const java::String& kind, const char* const* kinds)
{
    for ( int i = 0; kinds[i] != nullptr; i++ ) {
        if ( kind.equals(kinds[i]) ) {
            return true;
        }
    }
    return false;
}

WidgetDialogElement element(const JsonNode& node, const java::String& path,
                            java::TreeSet<java::String>& ids)
{
    static const char* const KINDS[] = { "column", "row", "textInput",
        "button", "tree", "action", "fileChooser", "fileFilter", "slider",
        "label", "checkbox", nullptr };
    static const char* const BOUND_KINDS[] = { "textInput", "tree",
        "fileFilter", "slider", "label", "checkbox", nullptr };
    static const char* const ACTION_KINDS[] = { "button", "action", nullptr };

    java::String kind = required(node, "kind", path);
    if ( !isOneOf(kind, KINDS) ) {
        invalid(path + ": unsupported kind " + kind);
    }
    java::String id = optional(node, "id");
    if ( !id.isEmpty() && !ids.add(id) ) {
        invalid(path + ": duplicate element id " + id);
    }
    java::String binding = optional(node, "binding");
    java::String action = optional(node, "action");
    if ( isOneOf(kind, BOUND_KINDS) && binding.isEmpty() ) {
        invalid(path + ": missing binding");
    }
    if ( isOneOf(kind, ACTION_KINDS) && action.isEmpty() ) {
        invalid(path + ": missing action");
    }
    java::ArrayList<WidgetDialogElement> children;
    const JsonNode& childNodes = node.path("children");
    if ( childNodes.isArray() ) {
        for ( long i = 0; i < childNodes.size(); i++ ) {
            children.add(element(*childNodes.get(i),
                path + ".children[" + java::String::valueOf(i) + "]", ids));
        }
    }
    return WidgetDialogElement(kind.c_str(), id.c_str(),
                               optional(node, "labelKey").c_str(),
                               binding.c_str(), action.c_str(), children);
}

/**
As `ObjectMapper.readTree`, but a source that is not JSON is an
`IllegalArgumentException`, as the other errors of the definitions.
*/
JsonNode readTree(java::InputStream* source)
{
    ObjectMapper json;
    JsonNode root = json.readTree(source);
    if ( !json.getReadProblem().isEmpty() ) {
        invalid("dialogs.json: " + json.getReadProblem());
    }
    return root;
}

}

void DialogPersistence::importDialogs(java::InputStream* source,
                                      Widget* widget)
{
    JsonNode root = readTree(source);
    if ( root.path("schemaVersion").asInt(-1) != 1 ) {
        invalid("dialogs.json: unsupported schemaVersion");
    }
    const JsonNode& dialogs = root.path("dialogs");
    if ( !dialogs.isArray() ) {
        invalid("dialogs.json: dialogs must be an array");
    }

    java::TreeSet<java::String> ids;
    for ( long i = 0; i < dialogs.size(); i++ ) {
        java::String path = "dialogs[" + java::String::valueOf(i) + "]";
        const JsonNode& node = *dialogs.get(i);
        java::String id = required(node, "id", path);
        if ( !ids.add(id) ||
             widget->getDialogById(id.c_str()) != nullptr ) {
            invalid(path + ": duplicate dialog id " + id);
        }
        java::String titleKey = required(node, "titleKey", path);
        bool modal = node.path("modal").asBoolean(false);
        const JsonNode& content = node.path("content");
        if ( !content.isArray() ) {
            invalid(path + ".content: expected array");
        }
        // C++ port note: the elements are read before the dialog is created,
        // so that an invalid element does not leave a dialog without owner
        java::TreeSet<java::String> elementIds;
        java::ArrayList<WidgetDialogElement> elements;
        for ( long j = 0; j < content.size(); j++ ) {
            elements.add(element(*content.get(j),
                path + ".content[" + java::String::valueOf(j) + "]", elementIds));
        }

        WidgetDialog* dialog = new WidgetDialog();
        dialog->setId(id.c_str());
        dialog->setTitleKey(titleKey.c_str());
        dialog->setModal(modal);
        for ( long j = 0; j < elements.size(); j++ ) {
            dialog->addElement(elements.get(j));
        }
        widget->addDialog(dialog);
    }
}
