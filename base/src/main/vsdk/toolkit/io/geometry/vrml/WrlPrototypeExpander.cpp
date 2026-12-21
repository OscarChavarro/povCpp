#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.h"

WrlPrototypeExpander::WrlPrototypeExpander(
    WrlResourceProvider *inProvider,
    java::ArrayList<WrlDiagnostic> *inDiagnostics):
    provider(inProvider),
    diagnostics(inDiagnostics),
    nodes(),
    routes(),
    instances(),
    libraries(),
    librariesByUrl(),
    baseUrls(),
    resolutions()
{
}

WrlPrototypeExpander::~WrlPrototypeExpander()
{
    for ( long i = 0; i < routes.size(); i++ ) {
        delete routes.get(i);
    }
    for ( long i = 0; i < nodes.size(); i++ ) {
        delete nodes.get(i);
    }
    for ( long i = 0; i < instances.size(); i++ ) {
        delete instances.get(i);
    }
    for ( long i = 0; i < libraries.size(); i++ ) {
        delete libraries.get(i);
    }
}

WrlDocument *
WrlPrototypeExpander::expand(
    const WrlDocument &document,
    const java::String &baseUrl,
    WrlResourceProvider *provider,
    java::ArrayList<WrlDiagnostic> *diagnostics)
{
    WrlPrototypeExpander expander(provider, diagnostics);
    expander.registerPrototypes(document, baseUrl);
    NodeCopies copies;
    java::ArrayList<WrlStatement> statements;
    for ( int i = 0; i < document.getStatementCount(); i++ ) {
        const WrlStatement &statement = document.getStatement(i);
        if ( statement.getKind() == WRL_NODE_STATEMENT ) {
            const WrlNode *copy = expander.copyNode(statement.getNode(), nullptr, &copies, 0, java::String());
            if ( copy != nullptr ) {
                statements.add(WrlStatement::ofNode(copy));
            }
        } else if ( statement.getKind() == WRL_ROUTE_STATEMENT ) {
            WrlRoute *route = expander.copyRoute(statement.getRoute(), &copies);
            if ( route != nullptr ) {
                statements.add(WrlStatement::ofRoute(route));
            }
        }
    }
    WrlDocument *expanded = new WrlDocument(document.getHeader(), statements, expander.nodes,
        java::ArrayList<WrlPrototype *>(), expander.routes);
    expander.nodes.clear();
    expander.routes.clear();
    return expanded;
}

void
WrlPrototypeExpander::report(WrlDiagnosticSeverity severity, int line, const java::String &message)
{
    if ( diagnostics != nullptr ) {
        diagnostics->add(WrlDiagnostic(severity, line, message));
    }
}

/// The prototypes of a document resolve their EXTERNPROTO URLs against its URL
void
WrlPrototypeExpander::registerPrototypes(const WrlDocument &document, const java::String &url)
{
    for ( int i = 0; i < document.getPrototypeCount(); i++ ) {
        baseUrls.put(document.getPrototype(i), url);
    }
}

/**
A document named by an EXTERNPROTO, read once; nullptr when it can not be
had or is not VRML 97 (a warning, since another URL may follow). Its
problems are reported on `line`, the one of the instance that needed it,
with their line in that document
*/
const WrlDocument *
WrlPrototypeExpander::loadLibrary(const java::String &url, int line)
{
    const WrlDocument *const *known = librariesByUrl.get(url);
    if ( known != nullptr ) {
        return *known;
    }
    librariesByUrl.put(url, nullptr);
    PersistenceElement *source = provider == nullptr ? nullptr : provider->open(url);
    if ( source == nullptr ) {
        return nullptr;
    }
    java::ArrayList<WrlDiagnostic> found;
    WrlDocument *library = ReaderWrl::readDocument(source, &found);
    delete source;
    if ( library == nullptr ) {
        // As a missing file: the next URL is tried (4.9.2)
        java::String reason = found.size() > 0 ? found.get(found.size() - 1).toString() : java::String();
        report(WRL_WARNING, line, url + " is not read as VRML 97 (" + reason + ")");
        return nullptr;
    }
    for ( long i = 0; i < found.size(); i++ ) {
        report(found.get(i).getSeverity(), line, java::String("in \"") + url + "\", line " +
            java::String::valueOf(found.get(i).getLine()) + ": " + found.get(i).getMessage());
    }
    libraries.add(library);
    librariesByUrl.put(url, library);
    registerPrototypes(*library, url);
    return library;
}

/**
The PROTO an EXTERNPROTO names (4.9.2): from the first of its URLs that
can be read, the PROTO named by the fragment, or the first PROTO of the
file without fragment. Its interface must hold the EXTERNPROTO's.
*/
const WrlPrototype *
WrlPrototypeExpander::resolve(const WrlPrototype *external, int line)
{
    const WrlPrototype *const *known = resolutions.get(external);
    if ( known != nullptr ) {
        return *known;
    }
    const java::String *base = baseUrls.get(external);
    const WrlPrototype *found = nullptr;
    for ( int i = 0; i < external->getUrlCount() && found == nullptr; i++ ) {
        const java::String &url = external->getUrl(i);
        const WrlDocument *library = loadLibrary(
            WrlResourceProvider::resolve(url, base == nullptr ? java::String() : *base), line);
        java::String name = WrlResourceProvider::getFragment(url);
        for ( int j = 0; library != nullptr && j < library->getStatementCount() && found == nullptr; j++ ) {
            const WrlStatement &statement = library->getStatement(j);
            if ( statement.getKind() == WRL_PROTO_STATEMENT && !statement.getPrototype()->isExternal() &&
                 (name.isEmpty() || statement.getPrototype()->getName().equals(name)) ) {
                found = statement.getPrototype();
            }
        }
    }
    if ( found == nullptr ) {
        report(WRL_WARNING, line, java::String("EXTERNPROTO ") + external->getName() +
            " is not found at any of its URLs; its instances are left out");
    } else {
        const WrlNodeType *outer = external->getNodeType();
        for ( int i = 0; i < outer->getDeclarationCount(); i++ ) {
            const WrlFieldDeclaration &declaration = outer->getDeclaration(i);
            const WrlFieldDeclaration *inner = found->getNodeType()->findDeclaration(declaration.getName());
            if ( inner == nullptr || inner->getType() != declaration.getType() ||
                 inner->getAccess() != declaration.getAccess() ) {
                report(WRL_WARNING, line, java::String("EXTERNPROTO ") + external->getName() + " declares " +
                    declaration.getName() + ", which its PROTO does not declare the same way");
            }
        }
    }
    resolutions.put(external, found);
    return found;
}

/**
The copy of a node, once per node and expansion scope, so that USE gives
the same copy as its DEF; nullptr for a node that is left out
*/
const WrlNode *
WrlPrototypeExpander::copyNode(
    const WrlNode *node,
    const WrlNode *instance,
    NodeCopies *copies,
    int depth,
    const java::String &rename)
{
    const WrlNode *const *known = copies->get(node);
    if ( known != nullptr ) {
        return *known;
    }
    const WrlNode *copy = node->getType()->getPrototype() != nullptr ?
        expandInstance(node, instance, copies, depth, rename) :
        copyBuiltIn(node, instance, copies, depth, rename);
    copies->put(node, copy);
    return copy;
}

const WrlNode *
WrlPrototypeExpander::copyBuiltIn(
    const WrlNode *node,
    const WrlNode *instance,
    NodeCopies *copies,
    int depth,
    const java::String &rename)
{
    java::ArrayList<WrlNodeField> fields;
    for ( int i = 0; i < node->getFieldCount(); i++ ) {
        const WrlNodeField &field = node->getField(i);
        if ( !field.isMapped() ) {
            fields.add(WrlNodeField(field.getName(), copyValue(field.getValue(), instance, copies, depth)));
            continue;
        }
        // An IS of a field takes the value of the instance; an IS of an event has nothing to copy
        const WrlFieldDeclaration *declaration = node->findDeclaration(field.getName());
        if ( declaration != nullptr && declaration->holdsValue() && instance != nullptr ) {
            WrlFieldValue value = instance->getValue(field.getIsTarget());
            if ( value.isKnown() ) {
                fields.add(WrlNodeField(field.getName(), value));
            }
        }
    }

    java::ArrayList<WrlFieldDeclaration> interfaceDeclarations;
    for ( int i = 0; i < node->getInterfaceDeclarationCount(); i++ ) {
        const WrlFieldDeclaration &declaration = node->getInterfaceDeclaration(i);
        WrlFieldValue value;
        bool withValue = false;
        if ( declaration.isMapped() ) {
            if ( declaration.holdsValue() && instance != nullptr ) {
                value = instance->getValue(declaration.getIsTarget());
                withValue = value.isKnown();
            }
        } else if ( declaration.hasValue() ) {
            value = copyValue(declaration.getValue(), instance, copies, depth);
            withValue = true;
        }
        interfaceDeclarations.add(WrlFieldDeclaration(declaration.getAccess(), declaration.getType(),
            declaration.getName(), withValue, value, java::String()));
    }

    // Routes written among fields are kept outside PROTO bodies only
    java::ArrayList<WrlStatement> statements;
    for ( int i = 0; i < node->getStatementCount() && instance == nullptr; i++ ) {
        const WrlStatement &statement = node->getStatement(i);
        if ( statement.getKind() == WRL_ROUTE_STATEMENT ) {
            WrlRoute *route = copyRoute(statement.getRoute(), copies);
            if ( route != nullptr ) {
                statements.add(WrlStatement::ofRoute(route));
            }
        }
    }

    WrlNode *copy = new WrlNode(node->getType(), rename.isEmpty() ? node->getDefName() : rename,
        fields, interfaceDeclarations, statements, node->getLine());
    nodes.add(copy);
    return copy;
}

/**
A PROTO instance: its values, IS and defaults resolved first, then the first
node of the body copied with them, in a new scope of names
*/
const WrlNode *
WrlPrototypeExpander::expandInstance(
    const WrlNode *node,
    const WrlNode *instance,
    NodeCopies *copies,
    int depth,
    const java::String &rename)
{
    if ( depth >= MAXIMUM_DEPTH ) {
        report(WRL_ERROR, node->getLine(), java::String("prototypes nest more than ") +
            java::String::valueOf(MAXIMUM_DEPTH) + " deep at " + node->getTypeName() +
            "; the instance is left out");
        return nullptr;
    }
    const WrlPrototype *prototype = node->getType()->getPrototype();
    if ( prototype->isExternal() ) {
        prototype = resolve(prototype, node->getLine());
    }
    if ( prototype == nullptr || prototype->getFirstNode() == nullptr ) {
        return nullptr;
    }

    const WrlNodeType *type = prototype->getNodeType();
    java::ArrayList<WrlNodeField> values;
    for ( int i = 0; i < type->getDeclarationCount(); i++ ) {
        const WrlFieldDeclaration &declaration = type->getDeclaration(i);
        if ( !declaration.holdsValue() ) {
            continue;
        }
        const WrlNodeField *field = node->findField(declaration.getName());
        WrlFieldValue value;
        if ( field == nullptr ) {
            NodeCopies defaults;
            value = copyValue(declaration.getValue(), nullptr, &defaults, depth + 1);
        } else if ( field->isMapped() ) {
            value = instance == nullptr ? WrlFieldValue() : instance->getValue(field->getIsTarget());
        } else if ( field->getValue().getType() == declaration.getType() ) {
            value = copyValue(field->getValue(), instance, copies, depth);
        }
        if ( value.isKnown() ) {
            values.add(WrlNodeField(declaration.getName(), value));
        }
    }
    WrlNode *resolved = new WrlNode(type, java::String(), values, java::ArrayList<WrlFieldDeclaration>(),
        java::ArrayList<WrlStatement>(), node->getLine());
    instances.add(resolved);

    NodeCopies body;
    return copyNode(prototype->getFirstNode(), resolved, &body, depth + 1,
        node->hasDefName() ? node->getDefName() : rename);
}

WrlFieldValue
WrlPrototypeExpander::copyValue(const WrlFieldValue &value, const WrlNode *instance, NodeCopies *copies, int depth)
{
    if ( value.getNodeCount() == 0 ) {
        return value;
    }
    java::ArrayList<const WrlNode *> copied;
    for ( int i = 0; i < value.getNodeCount(); i++ ) {
        const WrlNode *copy = copyNode(value.getNode(i), instance, copies, depth, java::String());
        if ( copy != nullptr ) {
            copied.add(copy);
        }
    }
    return WrlFieldValue::ofNodes(value.getType(), copied);
}

/// The route between the copies of its nodes; nullptr when a node is left out or is a PROTO instance
WrlRoute *
WrlPrototypeExpander::copyRoute(const WrlRoute *route, NodeCopies *copies)
{
    const WrlNode *const *from = copies->get(route->getFromNode());
    const WrlNode *const *to = copies->get(route->getToNode());
    if ( from == nullptr || to == nullptr || *from == nullptr || *to == nullptr ||
         route->getFromNode()->getType()->getPrototype() != nullptr ||
         route->getToNode()->getType()->getPrototype() != nullptr ) {
        report(WRL_WARNING, route->getLine(), java::String("ROUTE ") + route->getFromEvent() + " TO " +
            route->getToEvent() + " involves a PROTO instance or a left out node, and is left out");
        return nullptr;
    }
    WrlRoute *copy = new WrlRoute(*from, route->getFromEvent(), *to, route->getToEvent(), route->getLine());
    routes.add(copy);
    return copy;
}
