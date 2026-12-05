#include "java/lang/Integer.h"
#include "java/lang/NumberFormatException.h"
#include "java/util/ArrayList.txx"
#include "java/util/regex/Pattern.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"

const char* const Md2ViewerElementPath::ROOT = "md2";

static const char* const SEGMENT = "^([A-Za-z_]\\w*)(?:\\[(\\d+)\\])?$";
static const char* const CORNER_ARRAYS[] = {
    "vertexIndices", "texCoordIndices"
};

Md2ViewerElementPath::Segment::Segment() : name(), index(-1)
{
}

Md2ViewerElementPath::Segment::Segment(const java::String& name, int index)
    : name(name), index(index)
{
}

Md2ViewerElementPath::Element::Element(int index,
                                       const java::ArrayList<Segment>& rest)
    : index(index), rest(rest)
{
}

Md2ViewerElementPath::Md2ViewerElementPath()
{
}

bool Md2ViewerElementPath::isRoot(const java::String& elementName)
{
    return elementName.equals(ROOT);
}

Md2ViewerSelection* Md2ViewerElementPath::parse(
    const java::String& elementName, const java::String& type,
    const Md2Mesh* mesh)
{
    java::ArrayList<Segment> list;
    if ( !segments(elementName, &list) || list.size() < 2 ||
         !list.get(0).name.equals(ROOT) ) {
        return nullptr;
    }
    Element* triangle = element(list, "triangles", "triangle");
    if ( triangle != nullptr ) {
        int index = triangle->index;
        int emphasized = corner(triangle->rest);
        delete triangle;
        // C++ port note: Java checks that the triangles are not null; here,
        // that they have the two rows of every triangle
        if ( index >= mesh->numTriangles ||
             mesh->triangles.size() < 2L * mesh->numTriangles ) {
            return nullptr;
        }
        return new Md2ViewerSelection(Md2ViewerSelectionKind::TRIANGLE,
            index, emphasized, elementName, type);
    }
    Element* command = element(list, "glCommands", "glCommand");
    if ( command != nullptr ) {
        int index = command->index;
        delete command;
        if ( index < mesh->glCmdIsStrip.size() ) {
            return selection(index, elementName, type);
        }
    }
    return nullptr;
}

/**
C++ port note: Java receives the kind, which is always
`Md2ViewerSelectionKind::GL_COMMAND`.
*/
Md2ViewerSelection* Md2ViewerElementPath::selection(int index,
    const java::String& elementName, const java::String& type)
{
    return new Md2ViewerSelection(Md2ViewerSelectionKind::GL_COMMAND, index,
        -1, elementName, type);
}

/**
C++ port note: Java splits with `split("\\.", -1)`, which keeps the empty
texts around the dots, as this loop does.
*/
bool Md2ViewerElementPath::segments(const java::String& elementName,
                                    java::ArrayList<Segment>* outSegments)
{
    java::util::regex::Pattern pattern =
        java::util::regex::Pattern::compile(SEGMENT);
    int start = 0;

    while ( true ) {
        int dot = elementName.indexOf('.', start);
        java::String text = dot < 0 ? elementName.substring(start) :
            elementName.substring(start, dot);
        java::util::regex::Matcher match = pattern.matcher(text);
        if ( !match.matches() ) {
            return false;
        }
        java::String digits = match.group(2);
        outSegments->add(Segment(match.group(1),
            digits.isEmpty() ? -1 : indexOf(digits)));
        if ( dot < 0 ) {
            return true;
        }
        start = dot + 1;
    }
}

/// The value of the digits; one larger than any index when it overflows
int Md2ViewerElementPath::indexOf(const java::String& digits)
{
    try {
        return java::Integer::parseInt(digits);
    }
    catch ( const java::NumberFormatException& ) {
        return java::Integer::MAX_VALUE;
    }
}

/**
The index of `md2.<list>.<element>[k]` or `md2.<list>[k]`, and the
segments after it.
*/
Md2ViewerElementPath::Element* Md2ViewerElementPath::element(
    const java::ArrayList<Segment>& segments, const char* list,
    const char* element)
{
    const Segment& first = segments.get(1);
    if ( !first.name.equals(list) ) {
        return nullptr;
    }
    if ( first.index >= 0 ) {
        return new Element(first.index, subList(segments, 2));
    }
    const Segment* second = segments.size() > 2 ? &segments.get(2) : nullptr;
    if ( second == nullptr || !second->name.equals(element) ||
         second->index < 0 ) {
        return nullptr;
    }
    return new Element(second->index, subList(segments, 3));
}

int Md2ViewerElementPath::corner(const java::ArrayList<Segment>& rest)
{
    const Segment* array = rest.isEmpty() ? nullptr : &rest.get(0);
    if ( array == nullptr || !(array->name.equals(CORNER_ARRAYS[0]) ||
                               array->name.equals(CORNER_ARRAYS[1])) ) {
        return -1;
    }
    int index = array->index >= 0 ? array->index :
        (rest.size() > 1 ? rest.get(1).index : -1);
    return index >= 0 && index < 3 ? index : -1;
}

java::ArrayList<Md2ViewerElementPath::Segment> Md2ViewerElementPath::subList(
    const java::ArrayList<Segment>& segments, long from)
{
    java::ArrayList<Segment> rest;

    for ( long i = from; i < segments.size(); i++ ) {
        rest.add(segments.get(i));
    }
    return rest;
}
