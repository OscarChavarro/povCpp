#ifndef __GUI_VIEWER_COMMAND__
#define __GUI_VIEWER_COMMAND__

#include "java/lang/String.h"

class GuiViewerController;

/**
One command of a host to a `GuiViewerController`, as it travels between
processes: one JSON object per line (NDJSON, UTF-8, `\n` after it), with its
fields in this order:

    {"command":"selectElement","elementName":"md2.triangles.triangle[66]","type":"int[][]"}
    {"command":"unselectAllElements"}

`fromJson` never throws: a line that is not a JSON object, an unknown
command or a missing field give null and a warning in `Logger`, so every
port of Vitral behaves the same with a malformed line.

C++ port of Java's `vsdk.toolkit.gui.controllers.GuiViewerCommand`. C++
port notes: commands are values (the queue keeps copies); the element name
and the type of `UNSELECT_ALL_ELEMENTS` are empty (Java: null); the default
constructor, needed by the containers, gives `UNSELECT_ALL_ELEMENTS`; and
`fromJson` gives a new command, owned by the caller.
*/
class GuiViewerCommand {
private:
    java::String command;
    java::String elementName;
    java::String type;

    GuiViewerCommand(const java::String& command,
                     const java::String& elementName,
                     const java::String& type);

    static GuiViewerCommand* reject(const java::String& line,
                                    const char* reason);

public:
    /// The name of `GuiViewerController::selectElement` in the messages
    static const char* const SELECT_ELEMENT;
    /// The name of `GuiViewerController::unselectAllElements` in the messages
    static const char* const UNSELECT_ALL_ELEMENTS;

    // Only used by ArrayList
    GuiViewerCommand();

    /// The command that calls `selectElement(elementName, type)`
    static GuiViewerCommand selectElement(const java::String& elementName,
                                          const java::String& type);

    /// The command that calls `unselectAllElements()`
    static GuiViewerCommand unselectAllElements();

    /// `SELECT_ELEMENT` or `UNSELECT_ALL_ELEMENTS`
    const java::String& getCommand() const;

    /// The path of the element; empty for `UNSELECT_ALL_ELEMENTS`
    const java::String& getElementName() const;

    /// The type of the element; empty for `UNSELECT_ALL_ELEMENTS`
    const java::String& getType() const;

    /// Calls the method of the controller this command names
    void applyTo(GuiViewerController* controller) const;

    /// The command as a JSON object in one line, without its line end
    java::String toJson() const;

    /**
    @param line one line of NDJSON, with or without its line end
    @return the command of the line (new, owned by the caller), or null
    (with a warning in `Logger`) when it is not a JSON object, names an
    unknown command or lacks a field
    */
    static GuiViewerCommand* fromJson(const java::String& line);

    /**
    Appends a text to a JSON line, between quotes and with its escapes. It is
    for this class and `GuiViewerRequest` (Java: package access)
    */
    static void appendText(java::String& json, const java::String& text);

    bool equals(const GuiViewerCommand& other) const;
    bool operator==(const GuiViewerCommand& other) const;
    java::String toString() const;
};

#endif
