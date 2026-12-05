#ifndef __DIALOG_FORM_LAYOUT__
#define __DIALOG_FORM_LAYOUT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/dialog/components/DialogFileFilter.h"

class WidgetDialog;
class WidgetDialogElement;

/**
Form logic shared by the dialog hosts: the text inputs and buttons of a
form dialog (rows and columns only group them), and the file filters of a
file dialog.

C++ counterpart of Java's `vsdk.toolkit.gui.dialog.runtime.DialogFormLayout`.
C++ port notes: the elements are returned as pointers into the definition
(Java returns the same objects), and Java's `IllegalArgumentException` is
`java::IllegalArgumentException`, as in the C++ dialog hosts.
*/
class DialogFormLayout {
public:
    static const char* const KIND_TEXT_INPUT;
    static const char* const KIND_BUTTON;
    static const char* const KIND_ROW;
    static const char* const KIND_COLUMN;
    static const char* const KIND_FILE_CHOOSER;
    static const char* const KIND_FILE_FILTER;

    /**
    @param definition a form dialog
    @return its text inputs and buttons, depth first in the order of the
    definition (the children of rows and columns in place of them)
    @throws java::IllegalArgumentException for an element of another kind
    ("Unsupported form element: " + kind)
    */
    static java::ArrayList<const WidgetDialogElement*> flattenFormElements(
        const WidgetDialog* definition);

    /**
    @param definition a file dialog
    @return the filters (`fileFilter` children of its top level
    `fileChooser` elements), in order
    */
    static java::ArrayList<DialogFileFilter> collectFileFilters(
        const WidgetDialog* definition);

private:
    DialogFormLayout();

    static void addFormElement(
        const WidgetDialogElement* element,
        java::ArrayList<const WidgetDialogElement*>& leaves);
};

#endif
