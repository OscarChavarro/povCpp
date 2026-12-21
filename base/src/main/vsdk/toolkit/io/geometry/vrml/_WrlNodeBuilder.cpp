#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlNodeBuilder.h"

_WrlNodeBuilder::_WrlNodeBuilder(const char *typeName, bool inOmittingDefaults):
    type(WrlBuiltInNodeTypes::find(typeName)),
    defName(),
    fields(),
    omittingDefaults(inOmittingDefaults)
{
}

void
_WrlNodeBuilder::setDefName(const java::String &name)
{
    defName = name;
}

const WrlFieldDeclaration *
_WrlNodeBuilder::declarationOf(const char *field) const
{
    return type == nullptr ? nullptr : type->findDeclaration(field);
}

void
_WrlNodeBuilder::addValue(const char *field, const WrlFieldValue &value)
{
    const WrlFieldDeclaration *declaration = declarationOf(field);
    if ( declaration == nullptr ) {
        return;
    }
    WrlFieldValue typed;
    if ( value.getNodeCount() > 0 ) {
        java::ArrayList<const WrlNode *> nodes;
        for ( int i = 0; i < value.getNodeCount(); i++ ) {
            nodes.add(value.getNode(i));
        }
        typed = WrlFieldValue::ofNodes(declaration->getType(), nodes);
    } else if ( value.getStringCount() > 0 ) {
        java::ArrayList<java::String> strings;
        for ( int i = 0; i < value.getStringCount(); i++ ) {
            strings.add(value.getString(i));
        }
        typed = WrlFieldValue::ofStrings(declaration->getType(), strings);
    } else {
        java::ArrayList<double> numbers;
        for ( int i = 0; i < value.getNumberCount(); i++ ) {
            numbers.add(value.getNumber(i));
        }
        typed = WrlFieldValue::ofNumbers(declaration->getType(), numbers);
    }
    if ( omittingDefaults && declaration->hasValue() && declaration->getValue().equals(typed) ) {
        return;
    }
    fields.add(WrlNodeField(java::String(field), typed));
}

void
_WrlNodeBuilder::addBoolean(const char *field, bool value)
{
    addValue(field, WrlFieldValue::ofBoolean(value));
}

void
_WrlNodeBuilder::addNumber(const char *field, double value)
{
    addValue(field, WrlFieldValue::ofNumber(WRL_SFFLOAT, value));
}

void
_WrlNodeBuilder::addNumbers(const char *field, const java::ArrayList<double> &numbers)
{
    addValue(field, WrlFieldValue::ofNumbers(WRL_MFFLOAT, numbers));
}

void
_WrlNodeBuilder::addVector(const char *field, const Vector3Dd &value)
{
    java::ArrayList<double> numbers;
    numbers.add(value.x());
    numbers.add(value.y());
    numbers.add(value.z());
    addNumbers(field, numbers);
}

void
_WrlNodeBuilder::addRotation(const char *field, const Vector3Dd &axis, double angle)
{
    java::ArrayList<double> numbers;
    numbers.add(axis.x());
    numbers.add(axis.y());
    numbers.add(axis.z());
    numbers.add(angle);
    addNumbers(field, numbers);
}

void
_WrlNodeBuilder::addString(const char *field, const java::String &value)
{
    addValue(field, WrlFieldValue::ofString(value));
}

void
_WrlNodeBuilder::addStrings(const char *field, const java::ArrayList<java::String> &values)
{
    addValue(field, WrlFieldValue::ofStrings(WRL_MFSTRING, values));
}

void
_WrlNodeBuilder::addNode(const char *field, const WrlNode *node)
{
    if ( node != nullptr ) {
        java::ArrayList<const WrlNode *> nodes;
        nodes.add(node);
        addValue(field, WrlFieldValue::ofNodes(WRL_SFNODE, nodes));
    }
}

void
_WrlNodeBuilder::addNodes(const char *field, const java::ArrayList<const WrlNode *> &nodes)
{
    if ( nodes.size() > 0 ) {
        addValue(field, WrlFieldValue::ofNodes(WRL_MFNODE, nodes));
    }
}

const WrlNode *
_WrlNodeBuilder::build(java::ArrayList<WrlNode *> *owner) const
{
    WrlNode *node = new WrlNode(type, defName, fields, java::ArrayList<WrlFieldDeclaration>(),
        java::ArrayList<WrlStatement>(), 0);
    owner->add(node);
    return node;
}
