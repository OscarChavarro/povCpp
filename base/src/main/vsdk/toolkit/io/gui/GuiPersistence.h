#ifndef __GUI_PERSISTENCE__
#define __GUI_PERSISTENCE__

#include "java/io/InputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"

class Widget;

/**
Reads the Vitral widget GUI model (`etc/gui/english.json` and the other
languages) from its JSON representation, as `GuiPersistence` in the Java
and TypeScript ports: its commands (with their icons, relative to the
global data path), variables, menubar, popup menus (the submenus of both
are registered as popups too), button groups, dialogs and messages.

C++ port note: the JSON is read with the emulation of Jackson's
`ObjectMapper` (`jackson::databind`). When a part fails, the elements read
so far are released.
*/
class GuiPersistence : public FilePersistenceElement {
public:
    /**
    Imports the Vitral widget GUI model from the modern JSON representation.

    The public method name is preserved because older applications already
    call this entry point; only the on-disk format changed from Aquynza .gui
    text to JSON.

    @param source JSON definition (not closed)
    @param globalDataPath folder the paths of the icons are relative to
    @return a new context, owned by the caller
    @throws jackson::core::JsonProcessingException if the source is not JSON
    @throws ExceptionWidgetBadName if a part lacks its required name (or id)
    @throws java::UnsupportedOperationException for a boolean variable with
    a range (its range is fixed)
    */
    static Widget* importAquynzaGui(java::InputStream* source,
                                    const java::String& globalDataPath);

private:
    GuiPersistence();
};

#endif
