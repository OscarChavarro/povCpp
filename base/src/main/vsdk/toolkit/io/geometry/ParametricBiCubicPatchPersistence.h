#ifndef __PARAMETRIC_BI_CUBIC_PATCH_PERSISTENCE__
#define __PARAMETRIC_BI_CUBIC_PATCH_PERSISTENCE__

namespace org {
namespace w3c {
namespace dom {
class Document;
class Element;
class Node;
}
}
}

class ParametricBiCubicPatch;

/**
XML persistence of a `ParametricBiCubicPatch` defined by a contour curve:

    <ParametricBiCubicPatch approximationSteps="12" type="7">
      <ParametricCurve ...> ... </ParametricCurve>
    </ParametricBiCubicPatch>

(see `ParametricCurvePersistence`). A patch of control mesh, like a Bezier
patch, has no contour and can not be written. A `FERGUSON` patch is built
from its contour when read, so it can be evaluated; for the other types the
contour and the type are only set.
*/
class ParametricBiCubicPatchPersistence {
public:
    static const char* const rootName;

    /**
    @param nodeRoot a `ParametricBiCubicPatch` element
    @return a new patch with the type, the approximation steps and the
    contour curve of the element, owned by the caller with its contour
    @throws XmlException if the node is not a patch, it has no type or no
    contour curve, the contour of a Ferguson patch has not its 4 points, or
    something in it is malformed
    */
    static ParametricBiCubicPatch* nodeToParametricBiCubicPatch(
        const org::w3c::dom::Node* nodeRoot);

    /**
    @param patch patch to write
    @param document document that creates the nodes
    @return a new `ParametricBiCubicPatch` element, not yet in the document
    @throws XmlException if the patch has no contour curve
    */
    static org::w3c::dom::Element* toElement(ParametricBiCubicPatch* patch,
                                            org::w3c::dom::Document* document);
};

#endif
