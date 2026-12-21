#ifndef __GUI_VIEWER_LISTENER__
#define __GUI_VIEWER_LISTENER__

#include "java/lang/String.h"

/**
The requests a viewer sends to its host when the user acts inside the viewer:
the converse of GuiViewerController, whose commands go from the host to the
viewer. The host gives its listener to the viewer with
GuiViewerController::setGuiViewerListener and keeps its views (a tree of the
structure of the file, a view of its bytes) in step with what the user asked
for in the viewer; then it sends the viewer the commands of the new state, as
when the user acts in the views of the host.

C++ port of Java's `vsdk.toolkit.gui.controllers.GuiViewerListener`. C++
port note: Java declares an interface; here it is an abstract class.
*/
class GuiViewerListener {
public:
    virtual ~GuiViewerListener();

    /// The user asked the viewer to select nothing (with the escape key)
    virtual void unselectAllElementsRequested() = 0;

    /**
    The user picked an element in the viewer: the host selects it in its
    views, and then sends selectElement as usual
    @param elementName the path of the element, as selectElement receives it
    @param type the type of the element
    */
    virtual void selectElementRequested(const java::String& elementName,
                                        const java::String& type) = 0;
};

#endif
