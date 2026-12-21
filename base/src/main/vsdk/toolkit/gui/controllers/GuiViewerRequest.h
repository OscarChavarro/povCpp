#ifndef __GUI_VIEWER_REQUEST__
#define __GUI_VIEWER_REQUEST__

#include "java/lang/String.h"

class GuiViewerListener;

/**
One request of a viewer to its host, the converse of `GuiViewerCommand`, as
it travels between processes: one JSON object per line (NDJSON, UTF-8, `\n`
after it), with its fields in this order:

    {"request":"unselectAllElementsRequested"}
    {"request":"selectElementRequested","elementName":"wad.contents.Levels.E1M1.Geometry.vertices.vertex[7]","type":"Vector2Di"}

`fromJson` never throws: a line that is not a JSON object, has no request,
names an unknown request or lacks a field gives null and a warning in
`Logger`, so every port of Vitral behaves the same with a malformed line.

C++ port of Java's `vsdk.toolkit.gui.controllers.GuiViewerRequest`. C++
port notes: requests are values; the element name and the type of
`UNSELECT_ALL_ELEMENTS_REQUESTED` are empty (Java: null); `fromJson` gives a
new request, owned by the caller; and there is no null line (Java's `fromJson(null)` gives null,
as an empty line does here).
*/
class GuiViewerRequest {
private:
    java::String request;
    java::String elementName;
    java::String type;

    GuiViewerRequest(const java::String& request,
                     const java::String& elementName,
                     const java::String& type);

    static GuiViewerRequest* reject(const java::String& line,
                                    const char* reason);

public:
    /// The name of `GuiViewerListener::unselectAllElementsRequested` in the messages
    static const char* const UNSELECT_ALL_ELEMENTS_REQUESTED;
    /// The name of `GuiViewerListener::selectElementRequested` in the messages
    static const char* const SELECT_ELEMENT_REQUESTED;

    /// The request that calls `unselectAllElementsRequested()`
    static GuiViewerRequest unselectAllElementsRequested();

    /// The request that calls `selectElementRequested(elementName, type)`
    static GuiViewerRequest selectElementRequested(
        const java::String& elementName, const java::String& type);

    /// `UNSELECT_ALL_ELEMENTS_REQUESTED` or `SELECT_ELEMENT_REQUESTED`
    const java::String& getRequest() const;

    /// The path of the element; empty for `UNSELECT_ALL_ELEMENTS_REQUESTED`
    const java::String& getElementName() const;

    /// The type of the element; empty for `UNSELECT_ALL_ELEMENTS_REQUESTED`
    const java::String& getType() const;

    /// Calls the method of the listener this request names
    void applyTo(GuiViewerListener* listener) const;

    /// The request as a JSON object in one line, without its line end
    java::String toJson() const;

    /**
    @param line one line of NDJSON, with or without its line end
    @return the request of the line (new, owned by the caller), or null
    (with a warning in `Logger`) when it is not a JSON object, has no
    request, names an unknown one or lacks a field
    */
    static GuiViewerRequest* fromJson(const java::String& line);

    bool equals(const GuiViewerRequest& other) const;
    bool operator==(const GuiViewerRequest& other) const;
    java::String toString() const;
};

#endif
