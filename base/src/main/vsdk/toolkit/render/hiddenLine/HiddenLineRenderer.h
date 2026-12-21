#ifndef __HIDDEN_LINE_RENDERER__
#define __HIDDEN_LINE_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/RenderingElement.h"
class Camera;
class Calligraphic2DBuffer;
class Calligraphic3DBuffer;
class SimpleBody;
class PolyhedralBoundedSolid;
class _PolyhedralBoundedSolidFace;
class _AppelRenderGeneration;
class _AppelEdgeOutput;

class HiddenLineQuerySolid {
public:
    SimpleBody* body;
    PolyhedralBoundedSolid* solid;
    bool ownsSolid;

    HiddenLineQuerySolid()
        : body(0), solid(0), ownsSolid(false)
    {
    }
};

/**
This class implements the Appel's algorithm for hidden line rendering. :)

Its methods run on the calling thread; `ParallelHiddenLineRenderer` does the
same work with several threads, with the same results. Both prepare a
"render generation" (`prepareGeneration`) and process its edges with the
same code (`processEdgeRange`).

While a rendering runs, the visibility-query caches of its solids are in use
(see `PolyhedralBoundedSolid::beginVisibilityQueries`): renderings that share
a solid wait for each other, and the solids must not be edited until they
end (see `isQueryingSolid`).
*/
class HiddenLineRenderer : public RenderingElement {
public:
    static const int HIDDEN_LINE = 0;
    static const int VISIBLE_LINE = 1;
    static const int CONTOUR_LINE = 2;

    /// Diagnostic: when >= 0, processLineToBeDrawn logs the contour-crossing /
    /// segment-splitting decisions for the cached edge with this edgeIndex.
    static int debugEdgeIndex;

    class AppelSegmentDump : public RenderingElement {
    public:
        double tStart;
        double tEnd;
        Vector3Dd start;
        Vector3Dd end;
        Vector3Dd midpoint;
        int midpointQuantitativeInvisibility;
        java::ArrayList<int> midpointContributorFaceIds;
        java::String classification;

        AppelSegmentDump()
            : tStart(0), tEnd(0), midpointQuantitativeInvisibility(0)
        {
        }
    };

    class AppelEventDump : public RenderingElement {
    public:
        double lineParameter;
        int deltaQI;
        int contourEdgeIndex;
        int visibleFaceId;

        // Only used by ArrayList
        AppelEventDump()
            : lineParameter(0), deltaQI(0), contourEdgeIndex(0),
              visibleFaceId(0)
        {
        }
    };

    class AppelEdgeDump : public RenderingElement {
    public:
        int edgeIndex;
        int edgeType;
        java::String edgeTypeName;
        int face1Id;
        int face2Id;
        Vector3Dd start;
        Vector3Dd end;
        int initialQuantitativeInvisibility;
        java::ArrayList<AppelSegmentDump> segments;
        java::ArrayList<AppelEventDump> events;

        AppelEdgeDump()
            : edgeIndex(0), edgeType(0), face1Id(0), face2Id(0),
              initialQuantitativeInvisibility(0)
        {
        }
    };

    class AppelAlgorithmDump : public RenderingElement {
    public:
        java::ArrayList<AppelEdgeDump> edges;
    };

    static int isFaceVisibleFromCamera(
        _PolyhedralBoundedSolidFace* face,
        const Camera* camera);

    static void executeAppelAlgorithm(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet);

    /**
    As `executeAppelAlgorithm`, also presenting sets of free lines: lines
    that are not edges of the solids (i.e. curves, or a reference grid), given
    in world coordinates, which are hidden by the solids but do not hide
    anything. The visible and hidden parts of the lines of
    `inFreeLineSets[i]` are reported in `outVisibleFreeLineSets[i]` and
    `outHiddenFreeLineSets[i]`, so each set can be drawn with its own
    style.
    */
    static void executeAppelAlgorithm(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet,
        const java::ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets);

    /**
    As `executeAppelAlgorithm`, also collecting for each edge its
    sub-segments and their classification.
    @param outDump diagnostics (C++ port: an output parameter instead of the
    return value)
    */
    static void executeAppelAlgorithmWithDiagnostics(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet,
        AppelAlgorithmDump& outDump);

    static java::String edgeTypeName(int edgeType);

    /**
    @param solid a boundary representation
    @return true while a rendering (serial or parallel) is querying the
    solid, whose visibility-query caches are then in use: the solid must not
    be edited until it ends
    */
    static bool isQueryingSolid(const PolyhedralBoundedSolid* solid);

    // The steps of a rendering, shared with `ParallelHiddenLineRenderer`
    // (Java package methods)

    /**
    Prepares a rendering: builds the edge cache and the contour cache of the
    given bodies as seen by the given camera, and the projection of the
    camera.
    @param inSimpleBodyArray bodies to draw; those whose geometry is not a
    volume exported to a boundary representation are left out
    @param inCamera camera of the view; the generation keeps it, so it must
    stay unchanged while the generation is used
    @param collectDiagnostics true to collect the dump of each edge
    @param outGeneration the generation to prepare (a new one)
    */
    static void prepareGeneration(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        bool collectDiagnostics,
        _AppelRenderGeneration& outGeneration);

    /**
    Snapshots each solid's face planes and tolerance once (a solid shared by
    several bodies is prepared once), waiting while another rendering
    queries any of them.
    @param generation prepared rendering
    @param owner the rendering that takes the caches
    @param outQuerySolids the solids whose caches were begun, for
    `endVisibilityQueries`
    */
    static void beginVisibilityQueries(
        _AppelRenderGeneration& generation,
        const void* owner,
        java::ArrayList<PolyhedralBoundedSolid*>& outQuerySolids);

    /**
    Releases the caches taken by `beginVisibilityQueries`; nobody may be
    querying the solids any more.
    */
    static void endVisibilityQueries(
        java::ArrayList<PolyhedralBoundedSolid*>& querySolids,
        const void* owner);

    /**
    Processes the edges of a prepared rendering whose ordinals are in
    [`firstEdge`, `endEdge`), in order, reporting their segments (and
    diagnostics) in `output`. It only reads the generation and the solids,
    so disjoint ranges can be processed at the same time by several threads,
    each one with its own output.
    */
    static void processEdgeRange(
        _AppelRenderGeneration& generation,
        int firstEdge,
        int endEdge,
        _AppelEdgeOutput& output);

    /**
    Processes the free lines (see `executeAppelAlgorithm`) of a prepared
    rendering, on the calling thread.
    */
    static void processFreeLineSets(
        _AppelRenderGeneration& generation,
        const java::ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets);

private:
    static void runAppelAlgorithm(
        java::ArrayList<SimpleBody*>& inSimpleBodyArray,
        const Camera* inCamera,
        Calligraphic2DBuffer* outVisibleContourLineSet,
        Calligraphic2DBuffer* outVisibleNonContourLineSet,
        Calligraphic2DBuffer* outHiddenLineSet,
        bool collectDiagnostics,
        AppelAlgorithmDump& outDump,
        const java::ArrayList<Calligraphic3DBuffer*>* inFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>* outVisibleFreeLineSets,
        java::ArrayList<Calligraphic2DBuffer*>* outHiddenFreeLineSets);
};

#endif
