#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/dialog/runtime/DialogFormLayout.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetDialogElement.h"

const char* const DialogFormLayout::KIND_TEXT_INPUT = "textInput";
const char* const DialogFormLayout::KIND_BUTTON = "button";
const char* const DialogFormLayout::KIND_ROW = "row";
const char* const DialogFormLayout::KIND_COLUMN = "column";
const char* const DialogFormLayout::KIND_FILE_CHOOSER = "fileChooser";
const char* const DialogFormLayout::KIND_FILE_FILTER = "fileFilter";

java::ArrayList<const WidgetDialogElement*>
DialogFormLayout::flattenFormElements(const WidgetDialog* definition)
{
    java::ArrayList<const WidgetDialogElement*> leaves;
    const java::ArrayList<WidgetDialogElement>& elements =
        definition->getElements();

    for ( long i = 0; i < elements.size(); i++ ) {
        addFormElement(&elements.get(i), leaves);
    }
    return leaves;
}

void DialogFormLayout::addFormElement(
    const WidgetDialogElement* element,
    java::ArrayList<const WidgetDialogElement*>& leaves)
{
    const java::String& kind = element->getKind();

    if ( kind.equals(KIND_TEXT_INPUT) || kind.equals(KIND_BUTTON) ) {
        leaves.add(element);
    }
    else if ( kind.equals(KIND_ROW) || kind.equals(KIND_COLUMN) ) {
        const java::ArrayList<WidgetDialogElement>& children =
            element->getChildren();
        for ( long i = 0; i < children.size(); i++ ) {
            addFormElement(&children.get(i), leaves);
        }
    }
    else {
        throw java::IllegalArgumentException(
            java::String("Unsupported form element: ") + kind);
    }
}

java::ArrayList<DialogFileFilter> DialogFormLayout::collectFileFilters(
    const WidgetDialog* definition)
{
    java::ArrayList<DialogFileFilter> filters;
    const java::ArrayList<WidgetDialogElement>& elements =
        definition->getElements();

    for ( long i = 0; i < elements.size(); i++ ) {
        const WidgetDialogElement& element = elements.get(i);
        if ( !element.getKind().equals(KIND_FILE_CHOOSER) ) {
            continue;
        }
        const java::ArrayList<WidgetDialogElement>& children =
            element.getChildren();
        for ( long j = 0; j < children.size(); j++ ) {
            const WidgetDialogElement& filter = children.get(j);
            if ( filter.getKind().equals(KIND_FILE_FILTER) ) {
                filters.add(DialogFileFilter(filter.getBinding(),
                    filter.getLabelKey()));
            }
        }
    }
    return filters;
}
