#include "java/lang/Double.h"
#include "java/lang/Integer.h"
#include "java/lang/NumberFormatException.h"
#include "java/util/ArrayList.txx"
#include "java/util/StringTokenizer.h"
#include "org/w3c/dom/Document.h"
#include "org/w3c/dom/Element.h"
#include "org/w3c/dom/NodeList.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/io/XmlException.h"
#include "vsdk/toolkit/io/geometry/ParametricCurvePersistence.h"

const char* const ParametricCurvePersistence::rootName = "ParametricCurve";

namespace {
const char* const POINT = "Point";
const char* const VECTOR = "Vector3Dd";
const char* const APPROXIMATION_STEPS = "approximationSteps";
const char* const TYPE = "type";

/**
The vector of a `Vector3Dd` element: three numbers separated by white space.
@throws XmlException if it has not three numbers
*/
Vector3Dd toVector(const org::w3c::dom::Element* element)
{
    java::String text = element->getTextContent().trim();
    java::StringTokenizer tokens(text);
    java::ArrayList<java::String> coordinates;
    while ( tokens.hasMoreTokens() ) {
        coordinates.add(tokens.nextToken());
    }
    if ( coordinates.size() != 3 ) {
        throw XmlException(java::String("The vector \"") + text +
                           "\" has not three coordinates");
    }
    try {
        return Vector3Dd(java::Double::parseDouble(coordinates.get(0)),
                         java::Double::parseDouble(coordinates.get(1)),
                         java::Double::parseDouble(coordinates.get(2)));
    }
    catch ( const java::NumberFormatException& ) {
        throw XmlException(java::String("The vector \"") + text +
                           "\" is malformed");
    }
}

/** Java's `"" + v`. */
java::String text(double value)
{
    return java::Double::toString(value);
}
}

bool ParametricCurvePersistence::isElement(const org::w3c::dom::Node* node,
                                           const java::String& name)
{
    return node != nullptr &&
        node->getNodeType() == org::w3c::dom::Node::ELEMENT_NODE &&
        node->getNodeName().equals(name);
}

java::ArrayList<org::w3c::dom::Element*>
ParametricCurvePersistence::childElements(
    const org::w3c::dom::Element* parent, const java::String& name)
{
    java::ArrayList<org::w3c::dom::Element*> children;
    org::w3c::dom::NodeList nodes = parent->getChildNodes();
    for ( int i = 0; i < nodes.getLength(); i++ ) {
        if ( isElement(nodes.item(i), name) ) {
            children.add(static_cast<org::w3c::dom::Element*>(nodes.item(i)));
        }
    }
    return children;
}

int ParametricCurvePersistence::integerAttribute(
    const org::w3c::dom::Element* element, const java::String& name)
{
    java::String value = element->getAttribute(name).trim();
    try {
        return java::Integer::parseInt(value);
    }
    catch ( const java::NumberFormatException& ) {
        throw XmlException(java::String("The attribute ") + name + " \"" +
                           value + "\" is not an integer");
    }
}

ParametricCurve* ParametricCurvePersistence::nodeToParametricCurve(
    const org::w3c::dom::Node* nodeRoot)
{
    if ( !isElement(nodeRoot, rootName) ) {
        throw XmlException("The node is not a curve");
    }
    const org::w3c::dom::Element* curveElement =
        static_cast<const org::w3c::dom::Element*>(nodeRoot);
    ParametricCurve* curve = new ParametricCurve();
    try {
        if ( curveElement->hasAttribute(APPROXIMATION_STEPS) ) {
            curve->setApproximationSteps(
                integerAttribute(curveElement, APPROXIMATION_STEPS));
        }

        java::ArrayList<org::w3c::dom::Element*> points =
            childElements(curveElement, POINT);
        for ( long int i = 0; i < points.size(); i++ ) {
            org::w3c::dom::Element* point = points.get(i);
            if ( !point->hasAttribute(TYPE) ) {
                throw XmlException("A point has no type");
            }
            int type = integerAttribute(point, TYPE);
            java::ArrayList<org::w3c::dom::Element*> vectorElements =
                childElements(point, VECTOR);
            // An empty list stands for Java's null vectors
            java::ArrayList<Vector3Dd> vectors;
            for ( long int j = 0; j < vectorElements.size(); j++ ) {
                vectors.add(toVector(vectorElements.get(j)));
            }
            curve->addPoint(vectors, type);
        }
    }
    catch ( const XmlException& ) {
        delete curve;
        throw;
    }
    return curve;
}

org::w3c::dom::Element* ParametricCurvePersistence::toElement(
    ParametricCurve* curve, org::w3c::dom::Document* document)
{
    org::w3c::dom::Element* curveElement = document->createElement(rootName);
    curveElement->setAttribute(APPROXIMATION_STEPS,
        java::String::valueOf(curve->getApproximationSteps()));
    for ( int i = 0; i < curve->getPointSize(); i++ ) {
        org::w3c::dom::Element* point = document->createElement(POINT);
        point->setAttribute(TYPE, java::String::valueOf(curve->getPointType(i)));
        const java::ArrayList<Vector3Dd>& vectors = curve->getPointVector(i);
        for ( long int j = 0; j < vectors.size(); j++ ) {
            org::w3c::dom::Element* vector = document->createElement(VECTOR);
            const Vector3Dd& v = vectors.get(j);
            vector->setTextContent(text(v.x()) + " " + text(v.y()) + " " +
                                   text(v.z()));
            point->appendChild(vector);
        }
        curveElement->appendChild(point);
    }
    return curveElement;
}
