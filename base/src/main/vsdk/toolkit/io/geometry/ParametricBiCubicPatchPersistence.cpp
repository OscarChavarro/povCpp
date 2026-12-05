#include "java/util/ArrayList.txx"
#include "org/w3c/dom/Document.h"
#include "org/w3c/dom/Element.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/io/XmlException.h"
#include "vsdk/toolkit/io/geometry/ParametricBiCubicPatchPersistence.h"
#include "vsdk/toolkit/io/geometry/ParametricCurvePersistence.h"

const char* const ParametricBiCubicPatchPersistence::rootName =
    "ParametricBiCubicPatch";

namespace {
const char* const TYPE = "type";
const char* const APPROXIMATION_STEPS = "approximationSteps";

/**
A Ferguson patch takes the position and the two tangents of the first four
points of its contour.
@throws XmlException if the contour has not them
*/
void checkFergusonContour(ParametricCurve* contour)
{
    if ( contour->getPointSize() < 4 ) {
        throw XmlException(
            "The contour of a Ferguson patch has less than 4 points");
    }
    for ( int i = 0; i < 4; i++ ) {
        if ( contour->getPointVector(i).size() < 3 ) {
            throw XmlException(java::String("The point ") +
                java::String::valueOf(i) + " of the contour" +
                " of a Ferguson patch has not 3 vectors");
        }
    }
}
}

ParametricBiCubicPatch*
ParametricBiCubicPatchPersistence::nodeToParametricBiCubicPatch(
    const org::w3c::dom::Node* nodeRoot)
{
    if ( !ParametricCurvePersistence::isElement(nodeRoot, rootName) ) {
        throw XmlException("The node is not a patch");
    }
    const org::w3c::dom::Element* patchElement =
        static_cast<const org::w3c::dom::Element*>(nodeRoot);
    if ( !patchElement->hasAttribute(TYPE) ) {
        throw XmlException("The patch has no type");
    }
    int type = ParametricCurvePersistence::integerAttribute(patchElement,
                                                            TYPE);
    java::ArrayList<org::w3c::dom::Element*> curves =
        ParametricCurvePersistence::childElements(
            patchElement, ParametricCurvePersistence::rootName);
    if ( curves.size() == 0 ) {
        throw XmlException("The patch has no contour curve");
    }
    ParametricCurve* contour =
        ParametricCurvePersistence::nodeToParametricCurve(curves.get(0));

    ParametricBiCubicPatch* patch = new ParametricBiCubicPatch();
    try {
        int approximationSteps = patch->getApproximationSteps();
        if ( patchElement->hasAttribute(APPROXIMATION_STEPS) ) {
            approximationSteps = ParametricCurvePersistence::integerAttribute(
                patchElement, APPROXIMATION_STEPS);
        }
        if ( type == ParametricBiCubicPatch::FERGUSON ) {
            checkFergusonContour(contour);
            patch->buildFergusonPatch(contour);
        }
        else {
            patch->contourCurve = contour;
            patch->setType(type);
        }
        patch->setApproximationSteps(approximationSteps);
    }
    catch ( const XmlException& ) {
        delete contour;
        delete patch;
        throw;
    }
    return patch;
}

org::w3c::dom::Element* ParametricBiCubicPatchPersistence::toElement(
    ParametricBiCubicPatch* patch, org::w3c::dom::Document* document)
{
    if ( patch->contourCurve == nullptr ) {
        throw XmlException("The patch has no contour curve");
    }
    org::w3c::dom::Element* patchElement = document->createElement(rootName);
    patchElement->setAttribute(APPROXIMATION_STEPS,
        java::String::valueOf(patch->getApproximationSteps()));
    patchElement->setAttribute(TYPE, java::String::valueOf(patch->getType()));
    patchElement->appendChild(ParametricCurvePersistence::toElement(
        patch->contourCurve, document));
    return patchElement;
}
