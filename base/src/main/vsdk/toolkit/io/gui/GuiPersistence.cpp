#include "java/io/File.h"
#include "java/lang/Exception.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "java/util/Iterator.h"
#include "jackson/core/JsonProcessingException.h"
#include "jackson/databind/JsonNode.h"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/gui/widget/ExceptionWidgetBadName.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetButtonGroup.h"
#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuElement.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetBooleanVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetColorRgbVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetDoubleVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetIntegerVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetStringVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetVector3DVariable.h"
#include "vsdk/toolkit/io/gui/GuiPersistence.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"

using jackson::databind::JsonNode;
using jackson::databind::ObjectMapper;

namespace {


/**
As Java's `text`, that gives null for an absent or null field.
@return false for an absent or null field; otherwise true, with its text in
the value
*/
bool text(const JsonNode& node, const char* fieldName, java::String& value)
{
    const JsonNode* field = node.get(fieldName);
    if ( field == nullptr || field->isNull() ) {
        return false;
    }
    value = field->asText();
    return true;
}

java::String requiredText(const JsonNode& node, const char* fieldName)
{
    java::String value;
    if ( !text(node, fieldName, value) || value.length() == 0 ) {
        throw ExceptionWidgetBadName();
    }
    return value;
}

bool booleanValue(const JsonNode& node, const char* fieldName,
                  bool defaultValue)
{
    const JsonNode* value = node.get(fieldName);
    if ( value == nullptr || value->isNull() ) {
        return defaultValue;
    }
    if ( value->isBoolean() ) {
        return value->asBoolean();
    }
    java::String text = value->asText();
    return java::String("true").equalsIgnoreCase(text) ||
        java::String("on").equalsIgnoreCase(text);
}

void reportUnreadableImage(const java::String& filename,
                           const java::String& reason)
{
    java::System::err.println(("Warning: could not read the image file \"" +
                               filename + "\".").c_str());
    java::System::err.println(reason.c_str());
}

void loadCommandImage(WidgetCommand* command, const JsonNode& commandNode,
                      const char* fieldName,
                      const java::String& globalDataPath,
                      bool primary, bool transparency)
{
    java::String filename;
    if ( !text(commandNode, fieldName, filename) ) {
        return;
    }

    // C++ port note: the image readers give null, or an empty image, instead
    // of an exception for a file that can not be read
    java::String reason = "Image not recognized";
    try {
        java::File file((globalDataPath + "/" + filename).c_str());
        if ( transparency ) {
            RGBImageUncompressed* mask = ImagePersistence::importRGB(file);
            if ( mask != nullptr && mask->getXSize() > 0 ) {
                if ( primary ) {
                    command->setIconTransparency(mask);
                }
                else {
                    command->setSecondaryIconTransparency(mask);
                }
                return;
            }
            delete mask;
        }
        else {
            RGBAImageUncompressed* image = ImagePersistence::importRGBA(file);
            if ( image != nullptr && image->getXSize() > 0 ) {
                if ( primary ) {
                    command->setIcon(image);
                }
                else {
                    command->setSecondaryIcon(image);
                }
                return;
            }
            delete image;
        }
    }
    catch ( const java::Exception& e ) {
        reason = e.getMessage();
    }
    reportUnreadableImage(filename, reason);
}

void importCommands(const JsonNode& commandNodes, Widget* context,
                    const java::String& globalDataPath)
{
    if ( !commandNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < commandNodes.size(); i++ ) {
        const JsonNode& commandNode = commandNodes.path(i);
        // C++ port note: the id is read before the command is created, so
        // that none leaks when it is missing
        java::String id = requiredText(commandNode, "id");
        WidgetCommand* command = new WidgetCommand();
        // An absent name or brief (null in Java) is empty
        java::String name;
        java::String brief;
        text(commandNode, "name", name);
        text(commandNode, "brief", brief);
        command->setId(id);
        command->setName(name);
        command->setBrief(brief);

        const JsonNode* help = commandNode.get("help");
        if ( help != nullptr ) {
            if ( help->isArray() ) {
                for ( long j = 0; j < help->size(); j++ ) {
                    command->appendToHelp(help->path(j).asText());
                }
            }
            else {
                command->setHelp(help->asText());
            }
        }

        loadCommandImage(command, commandNode, "icon", globalDataPath, true, false);
        loadCommandImage(command, commandNode, "secondaryIcon", globalDataPath, false, false);
        loadCommandImage(command, commandNode, "iconTransparency", globalDataPath, true, true);
        loadCommandImage(command, commandNode, "secondaryIconTransparency", globalDataPath, false, true);
        command->applyTransparency();
        command->applySecondTransparency();

        context->addCommand(command);
    }
}

WidgetVariable* buildVariable(const JsonNode& variableNode)
{
    java::String id = requiredText(variableNode, "id");
    java::String type;
    java::String range;
    java::String initialValue;
    bool hasType = text(variableNode, "type", type);
    bool hasRange = text(variableNode, "range", range);
    bool hasInitialValue = text(variableNode, "initialValue", initialValue);

    WidgetVariable* variable = nullptr;
    if ( hasType && type.equalsIgnoreCase("double") ) {
        variable = new WidgetDoubleVariable();
    }
    else if ( hasType &&
              (type.equalsIgnoreCase("Vector3D") ||
               type.equalsIgnoreCase("Vector3Dd")) ) {
        variable = new WidgetVector3DVariable();
    }
    else if ( hasType && type.equalsIgnoreCase("ColorRgb") ) {
        variable = new WidgetColorRgbVariable();
    }
    else if ( hasType && type.equalsIgnoreCase("Integer") ) {
        variable = new WidgetIntegerVariable();
    }
    else if ( hasType && type.equalsIgnoreCase("boolean") ) {
        variable = new WidgetBooleanVariable();
    }
    else if ( hasType && type.equalsIgnoreCase("String") ) {
        variable = new WidgetStringVariable();
    }

    if ( variable == nullptr ) {
        return nullptr;
    }

    variable->setName(id);
    try {
        if ( hasRange ) {
            variable->setValidRange(range);
        }
    }
    catch ( ... ) {
        delete variable;
        throw;
    }
    if ( hasInitialValue ) {
        variable->setInitialvalue(initialValue);
    }
    return variable;
}

void importVariables(const JsonNode& variableNodes, Widget* context)
{
    if ( !variableNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < variableNodes.size(); i++ ) {
        WidgetVariable* variable = buildVariable(variableNodes.path(i));
        if ( variable != nullptr ) {
            context->addVariable(variable);
        }
    }
}

WidgetMenuElement* buildMenuItem(const JsonNode& itemNode, Widget* context)
{
    WidgetMenuItem* item = new WidgetMenuItem(context);
    java::String name;
    if ( text(itemNode, "name", name) ) {
        item->setName(name);
    }

    const JsonNode& modifiers = itemNode.path("modifiers");
    if ( modifiers.isArray() ) {
        for ( long i = 0; i < modifiers.size(); i++ ) {
            item->addModifier(modifiers.path(i).asText());
        }
    }

    return item;
}

WidgetMenu* buildMenu(const JsonNode& menuNode, Widget* context,
                      bool registerChildPopups)
{
    java::String name = requiredText(menuNode, "name");
    WidgetMenu* menu = new WidgetMenu(context);
    menu->setName(name);

    const JsonNode& children = menuNode.path("children");
    try {
        if ( children.isArray() ) {
            for ( long i = 0; i < children.size(); i++ ) {
                const JsonNode& child = children.path(i);
                java::String type;
                bool hasType = text(child, "type", type);
                if ( hasType && type.equals("menu") ) {
                    WidgetMenu* childMenu =
                        buildMenu(child, context, registerChildPopups);
                    if ( registerChildPopups ) {
                        context->addPopupMenu(childMenu);
                    }
                    menu->addChild(childMenu);
                }
                else if ( hasType && type.equals("item") ) {
                    menu->addChild(buildMenuItem(child, context));
                }
            }
        }
    }
    catch ( ... ) {
        // The context, that is released, owns the menu and its children
        context->addPopupMenu(menu);
        throw;
    }

    return menu;
}

void importMenubar(const JsonNode& menubarNode, Widget* context)
{
    if ( menubarNode.isMissingNode() || menubarNode.isNull() ) {
        return;
    }
    context->setMenubar(buildMenu(menubarNode, context, true));
}

void importPopups(const JsonNode& popupNodes, Widget* context)
{
    if ( !popupNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < popupNodes.size(); i++ ) {
        context->addPopupMenu(buildMenu(popupNodes.path(i), context, true));
    }
}

void importButtonGroups(const JsonNode& buttonGroupNodes, Widget* context)
{
    if ( !buttonGroupNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < buttonGroupNodes.size(); i++ ) {
        const JsonNode& buttonGroupNode = buttonGroupNodes.path(i);
        java::String name = requiredText(buttonGroupNode, "name");
        WidgetButtonGroup* group = new WidgetButtonGroup(context);
        group->setName(name);
        group->setShowIcons(booleanValue(buttonGroupNode, "showIcons", false));
        group->setShowText(booleanValue(buttonGroupNode, "showText", false));
        group->setTitle(booleanValue(buttonGroupNode, "showTitle", false));

        java::String direction;
        if ( text(buttonGroupNode, "direction", direction) &&
             direction.equals("horizontal") ) {
            group->setDirection(WidgetButtonGroup::HORIZONTAL);
        }
        else {
            group->setDirection(WidgetButtonGroup::VERTICAL);
        }

        const JsonNode& commands = buttonGroupNode.path("commands");
        if ( commands.isArray() ) {
            for ( long j = 0; j < commands.size(); j++ ) {
                group->addCommandByName(commands.path(j).asText());
            }
        }

        context->addButtonGroup(group);
    }
}

void addTextArray(const JsonNode& source,
                  java::ArrayList<java::String>& destination)
{
    if ( !source.isArray() ) {
        return;
    }
    for ( long i = 0; i < source.size(); i++ ) {
        destination.add(source.path(i).asText());
    }
}

WidgetDialog* buildDialog(const JsonNode& dialogNode, Widget* context)
{
    java::String id = requiredText(dialogNode, "id");
    WidgetDialog* dialog = new WidgetDialog();
    // An absent name (null in Java) is empty
    java::String name;
    text(dialogNode, "name", name);
    dialog->setId(id);
    dialog->setName(name);
    dialog->setCollapsable(booleanValue(dialogNode, "collapsable", false));

    java::String orientation;
    if ( text(dialogNode, "orientation", orientation) ) {
        if ( orientation.equals("horizontal") ) {
            dialog->setOrientation(WidgetDialog::ORIENTATION_HORIZONTAL);
        }
        else if ( orientation.equals("vertical") ) {
            dialog->setOrientation(WidgetDialog::ORIENTATION_VERTICAL);
        }
    }

    addTextArray(dialogNode.path("variables"), dialog->getPendingVariableNames());
    addTextArray(dialogNode.path("commands"), dialog->getPendingCommandNames());
    addTextArray(dialogNode.path("dialogRefs"), dialog->getPendingDialogRefNames());

    const JsonNode& children = dialogNode.path("dialogs");
    try {
        if ( children.isArray() ) {
            for ( long i = 0; i < children.size(); i++ ) {
                dialog->getChildren().add(buildDialog(children.path(i), context));
            }
        }
    }
    catch ( ... ) {
        // The context, that is released, owns the dialog and its children
        context->addDialog(dialog);
        throw;
    }

    return dialog;
}

void importDialogs(const JsonNode& dialogNodes, Widget* context)
{
    if ( !dialogNodes.isArray() ) {
        return;
    }

    for ( long i = 0; i < dialogNodes.size(); i++ ) {
        context->addDialog(buildDialog(dialogNodes.path(i), context));
    }
}

void importMessages(const JsonNode& messagesNode, Widget* context)
{
    if ( !messagesNode.isObject() ) {
        return;
    }

    // C++ port note: Jackson's `fields()` are its `fieldNames()` and their
    // values
    java::Iterator<java::String> fields = messagesNode.fieldNames();
    while ( fields.hasNext() ) {
        const java::String& field = fields.next();
        context->addMessage(field, messagesNode.path(field).asText());
    }
}

}

Widget* GuiPersistence::importAquynzaGui(java::InputStream* source,
                                         const java::String& globalDataPath)
{
    ObjectMapper json;
    JsonNode root = json.readTree(source);
    if ( !json.getReadProblem().isEmpty() ) {
        // C++ port note: the mapper does not throw, so the exception of
        // Jackson for a source that is not JSON is thrown here
        throw jackson::core::JsonProcessingException(json.getReadProblem());
    }
    Widget* context = new Widget();

    try {
        importCommands(root.path("commands"), context, globalDataPath);
        importVariables(root.path("variables"), context);
        importMenubar(root.path("menubar"), context);
        importPopups(root.path("popups"), context);
        importButtonGroups(root.path("buttonGroups"), context);
        importDialogs(root.path("dialogs"), context);
        importMessages(root.path("messages"), context);
    }
    catch ( ... ) {
        delete context;
        throw;
    }

    return context;
}
