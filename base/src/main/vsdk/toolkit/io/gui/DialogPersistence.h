#ifndef __DIALOG_PERSISTENCE__
#define __DIALOG_PERSISTENCE__

#include "java/io/InputStream.h"
#include "java/lang/IllegalArgumentException.h"

class Widget;

/**
Reads the shared, ordered dialog definitions (`etc/gui/dialogs.json`)
without toolkit dependencies, as `DialogPersistence` in the Java and
TypeScript ports: each dialog becomes a `WidgetDialog` of the GUI context,
with its title key, its modality and its `WidgetDialogElement`s.

The definitions are validated as in Java: schema version 1, unique dialog
and element identifiers, known element kinds, and the bindings and actions
each kind needs. Failures are `java::IllegalArgumentException` exceptions with the
messages of the Java `IllegalArgumentException`s.

C++ port note: the source is read with the emulation of Jackson's
`ObjectMapper`, as in Java, but a source that is not JSON is a
`java::IllegalArgumentException` too (Java lets Jackson's
`JsonProcessingException` pass).
*/
class DialogPersistence {
public:
    /**
    @param source stream with the JSON dialog definitions, read to its end
    @param widget GUI context receiving the dialogs (it owns them)
    */
    static void importDialogs(java::InputStream* source, Widget* widget);

private:
    DialogPersistence();
};

#endif
