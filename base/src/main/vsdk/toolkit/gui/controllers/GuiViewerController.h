#ifndef __GUI_VIEWER_CONTROLLER__
#define __GUI_VIEWER_CONTROLLER__

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/Controller.h"

class GuiViewerListener;

/**
The commands a host application sends to a viewer about the elements of the
file the viewer shows: when the user selects an element in a view of the host
(a tree of the structure of the file, a view of its bytes), the host tells the
viewer, which may highlight it, describe it and center its camera on it.

Every method does nothing by default, so a host may send any command to any
viewer, and a viewer overrides only the commands it understands.

Elements are named by paths of segments separated by dots, from the root of
the file to the element, with the index of an element of an array between
brackets, such as `"md2.triangles.triangle[66]"`. The first segment is the
format of the file. Each viewer documents the paths it understands, and
ignores the others.

A host may send commands before the viewer has loaded its file: the viewer
keeps the last one and applies it when the file is loaded. A host in another
process sends the same commands as `GuiViewerCommand` lines.

What the user asks for inside the viewer goes the other way, to the
`GuiViewerListener` of the host.

C++ port of Java's `vsdk.toolkit.gui.controllers.GuiViewerController`. C++
port note: Java declares an interface with default methods; here it is a
`Controller` with empty virtual methods, as in TypeScript.
*/
class GuiViewerController : public Controller {
public:
    virtual ~GuiViewerController();

    /**
    @param elementName the path of the element the user selected, such as
    `"md2.glCommands.glCommand[5]"`
    @param type the type of the element as the host knows it, such as
    `"Md2GlCommand"` or `"int[][]"`
    */
    virtual void selectElement(const java::String& elementName,
                               const java::String& type);

    /// The user selected nothing, or the whole file
    virtual void unselectAllElements();

    /**
    @param listener where the viewer sends the requests of the user, or null
    for none (not owned). A viewer that sends no requests ignores it.
    */
    virtual void setGuiViewerListener(GuiViewerListener* listener);
};

#endif
