#ifndef __WRL_PROTOTYPE_EXPANDER__
#define __WRL_PROTOTYPE_EXPANDER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.h"

/**
Expansion of the prototypes of a VRML 97 document (4.8, 4.9): gives a new
document with the same scene and only built-in node types. Each PROTO
instance becomes a copy of the first node of its body, with every `IS`
replaced by the value of the instance (or the default of the interface),
and the DEF name of the instance when it has one. EXTERNPROTO instances are
expanded from the PROTO their URLs name, read through a
`WrlResourceProvider`.

What the expansion leaves out, as VRML draws nothing of it: PROTO
declarations; the other nodes and the routes of PROTO bodies; `IS`
mappings of events; instances of an EXTERNPROTO that can not be read; and
routes to or from a PROTO instance. Each of the last two gives a warning.
*/
class WrlPrototypeExpander {
  private:
    static const int MAXIMUM_DEPTH = 64;

    typedef java::HashMap<const WrlNode *, const WrlNode *> NodeCopies;

    WrlResourceProvider *provider;
    java::ArrayList<WrlDiagnostic> *diagnostics;
    java::ArrayList<WrlNode *> nodes;
    java::ArrayList<WrlRoute *> routes;
    java::ArrayList<WrlNode *> instances;
    java::ArrayList<WrlDocument *> libraries;
    java::HashMap<java::String, const WrlDocument *> librariesByUrl;
    java::HashMap<const WrlPrototype *, java::String> baseUrls;
    java::HashMap<const WrlPrototype *, const WrlPrototype *> resolutions;

    WrlPrototypeExpander(WrlResourceProvider *inProvider, java::ArrayList<WrlDiagnostic> *inDiagnostics);

    void report(WrlDiagnosticSeverity severity, int line, const java::String &message);
    void registerPrototypes(const WrlDocument &document, const java::String &url);
    const WrlDocument *loadLibrary(const java::String &url, int line);
    const WrlPrototype *resolve(const WrlPrototype *external, int line);

    const WrlNode *copyNode(
        const WrlNode *node, const WrlNode *instance, NodeCopies *copies, int depth,
        const java::String &rename);
    const WrlNode *copyBuiltIn(
        const WrlNode *node, const WrlNode *instance, NodeCopies *copies, int depth,
        const java::String &rename);
    const WrlNode *expandInstance(
        const WrlNode *node, const WrlNode *instance, NodeCopies *copies, int depth,
        const java::String &rename);
    WrlFieldValue copyValue(const WrlFieldValue &value, const WrlNode *instance, NodeCopies *copies, int depth);
    WrlRoute *copyRoute(const WrlRoute *route, NodeCopies *copies);

  public:
    ~WrlPrototypeExpander();
    WrlPrototypeExpander(const WrlPrototypeExpander &) = delete;
    WrlPrototypeExpander &operator=(const WrlPrototypeExpander &) = delete;

    /**
    @param baseUrl the URL of the document, to resolve the relative URLs of
    its EXTERNPROTOs
    @param provider may be nullptr: then no EXTERNPROTO is expanded
    @param diagnostics where problems are added; may be nullptr
    @return the expanded document, to be deleted by the caller; it shares
    nothing with the given one
    */
    static WrlDocument *expand(
        const WrlDocument &document,
        const java::String &baseUrl,
        WrlResourceProvider *provider,
        java::ArrayList<WrlDiagnostic> *diagnostics);
};

#endif
