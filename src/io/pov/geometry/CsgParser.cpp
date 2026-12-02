/**
This file parses POV-style constructive solid geometry blocks.

Note on algorithmic scope: by default the parsed CSG tree is evaluated by
collecting surface intersections and filtering them with point-membership
inside tests (CsgMorganRulesEvaluator), not by merging full
in/out ray classifications as in [ROTH1982] Scott D. Roth, "Ray Casting for
Modeling Solids", Computer Graphics and Image Processing 18, 109-144 (1982).
When ParserContext::usesCsgRoth() is set (-csgRoth), the CSG nodes use the
ROTH evaluator instead, which implements [ROTH1982]'s ray-segment
classification (see CsgRaySegmentEvaluator).
*/
#include "io/pov/geometry/CsgParser.h"
#include "io/pov/geometry/SceneBuilder.h"
#include "io/pov/geometry/GeometryBuilder.h"
#include "io/pov/geometry/BicubicPatchParser.h"
#include "io/pov/geometry/BlobParser.h"
#include "io/pov/geometry/BoxParser.h"
#include "io/pov/geometry/HeightFieldParser.h"
#include "io/pov/geometry/PlaneParser.h"
#include "io/pov/geometry/PolyParser.h"
#include "io/pov/geometry/QuadricParser.h"
#include "io/pov/geometry/SphereParser.h"
#include "io/pov/geometry/TriangleParser.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "environment/intersection/ProjectedTriangleTraversal.h"
#include "environment/intersection/ProjectedTriangleTraversal.h"
#include "io/pov/light/LightSourceParser.h"
#include "io/pov/parser/ParseErrorReporter.h"
#include "io/pov/parser/ParseHelpers.h"
#include "io/pov/parser/PrimitiveParser.h"
#include "java/util/ArrayList.txx"

static void
addCsgShape(ConstructiveSolidGeometry *container, SimpleBodyBuilder *shape)
{
    shape->addToCsg(container);
    delete shape;
}

static void
flushPendingTriangles(
    ConstructiveSolidGeometry *container,
    java::ArrayList<SimpleBodyBuilder *> &pendingTriangles)
{
    if (pendingTriangles.size() == 0) {
        return;
    }
    if (pendingTriangles.size() == 1) {
        addCsgShape(container, pendingTriangles.get(0));
        pendingTriangles.clear();
        return;
    }

    bool eligible = true;
    Material * const sharedMaterial = pendingTriangles.get(0)->getMaterial();
    for (long int i = 0; i < pendingTriangles.size() && eligible; i++) {
        SimpleBodyBuilder *candidate = pendingTriangles.get(i);
        if (candidate->getTransformation() != nullptr ||
            candidate->getShapeColor() != nullptr ||
            candidate->getMaterial() != sharedMaterial) {
            eligible = false;
        }
    }

    if (!eligible) {
        for (long int i = 0; i < pendingTriangles.size(); i++) {
            addCsgShape(container, pendingTriangles.get(i));
        }
        pendingTriangles.clear();
        return;
    }

    for (long int i = 1; i < pendingTriangles.size(); i++) {
        pendingTriangles.get(i)->releaseMaterial();
    }
    SimpleBodyBuilder *mergedBuilder = new SimpleBodyBuilder(
        new TriangleMesh(), pendingTriangles.get(0)->releaseMaterial(), nullptr);
    ProjectedTriangleTraversal *mergedMesh = mergedBuilder->enableProjectedTriangleTraversal();
    for (long int i = 0; i < pendingTriangles.size(); i++) {
        mergedMesh->appendFrom(*pendingTriangles.get(i)->getTriangleTraversal(), 0);
    }

    for (long int i = 0; i < pendingTriangles.size(); i++) {
        delete pendingTriangles.get(i);
    }
    pendingTriangles.clear();

    addCsgShape(container, mergedBuilder);
}

SimpleBodyBuilder *
CsgParser::parse(CsgOperation booleanSetOperation, ParserContext &ctx, bool isNested)
{
    ConstructiveSolidGeometry *container = nullptr;
    SimpleBodyBuilder *containerShape = nullptr;
    SimpleBodyBuilder *localShape;
    bool firstShapeParsed = false;
    java::ArrayList<SimpleBodyBuilder *> pendingTriangles;

    if (ctx.usesCsgRoth()) {
        // The Roth (ray-segment) algorithm needs DIFFERENCE kept as a
        // distinct geometryType (see CsgRaySegmentEvaluator),
        // unlike the point-membership path below which folds it into an
        // INTERSECTION container plus per-child invert().
        ConstructiveSolidGeometry *rothContainer =
            new ConstructiveSolidGeometry(booleanSetOperation, CsgBodyEvaluator::ROTH);
        rothContainer->setTopLevel(!isNested);
        container = rothContainer;

    } else if (booleanSetOperation == CsgOperation::UNION) {
        container = GeometryBuilder::getCsgUnion();

    } else if ((booleanSetOperation == CsgOperation::INTERSECTION) ||
               (booleanSetOperation == CsgOperation::DIFFERENCE)) {
        container = GeometryBuilder::getCsgIntersection();
    }

    if (container == nullptr) {
        return nullptr;
    }

    ParseHelpers::getExpectedToken(Tokenizer::LEFT_CURLY_TOKEN, ctx);

    {
        bool Exit_Flag = false;
        while (!Exit_Flag) {
            ctx.tokenStream().getToken();
            if (ctx.token().getTokenId() != Tokenizer::TRIANGLE_TOKEN) {
                flushPendingTriangles(container, pendingTriangles);
            }
            switch (ctx.token().getTokenId()) {
            case Tokenizer::IDENTIFIER_TOKEN:
            {
                int constantId;
                if ((constantId = ctx.findConstant()) != -1) {
                    if ((ctx.constants()[(int)constantId].getConstantType() ==
                            ParseGlobals::CSG_INTERSECTION_CONSTANT) ||
                        (ctx.constants()[(int)constantId].getConstantType() ==
                            ParseGlobals::CSG_UNION_CONSTANT) ||
                        (ctx.constants()[(int)constantId].getConstantType() ==
                            ParseGlobals::CSG_DIFFERENCE_CONSTANT)) {
                        delete container;
                        delete containerShape;
                        containerShape = new SimpleBodyBuilder(
                            *(SimpleBodyBuilder *)ctx.constants()[(int)constantId]
                                .getConstantData());
                        container = containerShape->getCsg();
                    } else {
                        ParseErrorReporter::typeError(ctx);
                    }
                } else {
                    ParseErrorReporter::reportUndeclared(ctx);
                }
                break;
            }

            case Tokenizer::LIGHT_SOURCE_TOKEN:
                localShape = SceneBuilder::wrap(LightSourceParser::parseLightSource(ctx));
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::SPHERE_TOKEN:
                localShape = SphereParser::parseSphere(ctx);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::PLANE_TOKEN:
                localShape = PlaneParser::parsePlane(ctx);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::TRIANGLE_TOKEN:
                localShape = TriangleParser::parseTriangle(ctx);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                pendingTriangles.add(localShape);
                break;


            case Tokenizer::QUADRIC_TOKEN:
                localShape = QuadricParser::parseQuadric(ctx);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::HEIGHT_FIELD_TOKEN:
                localShape = HeightFieldParser::parseHeightField(ctx);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::CUBIC_TOKEN:
                localShape = PolyParser::parsePoly(3, ctx);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::QUARTIC_TOKEN:
                localShape = PolyParser::parsePoly(4, ctx);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::POLY_TOKEN:
                localShape = PolyParser::parsePoly(0, ctx);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::BOX_TOKEN:
                localShape = BoxParser::parseBox(ctx);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::BLOB_TOKEN:
                localShape = BlobParser::parseBlob(ctx);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::BICUBIC_PATCH_TOKEN:
                localShape = BicubicPatchParser::parseBicubicPatch(ctx);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::UNION_TOKEN:
                localShape = CsgParser::parse(CsgOperation::UNION, ctx, true);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::INTERSECTION_TOKEN:
                localShape = CsgParser::parse(CsgOperation::INTERSECTION, ctx, true);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            case Tokenizer::DIFFERENCE_TOKEN:
                localShape = CsgParser::parse(CsgOperation::DIFFERENCE, ctx, true);
                if ((booleanSetOperation == CsgOperation::DIFFERENCE) && firstShapeParsed &&
                    !ctx.usesCsgRoth()) {
                    localShape->invert();
                }
                firstShapeParsed = true;
                addCsgShape(container, localShape);
                break;

            default:
                ctx.tokenStream().ungetToken();
                Exit_Flag = true;
                break;
            }
        }
    }

    {
        bool Exit_Flag = false;
        while (!Exit_Flag) {
            ctx.tokenStream().getToken();
            switch (ctx.token().getTokenId()) {
            case Tokenizer::RIGHT_CURLY_TOKEN:
                Exit_Flag = true;
                break;

            case Tokenizer::TRANSLATE_TOKEN:
            {
                Vector3Dd localVector;
                PrimitiveParser::parseVector(&localVector, ctx);
                if (containerShape == nullptr) {
                    containerShape = SceneBuilder::wrap(container);
                }
                containerShape->translateOwnerOnly(&localVector);
                break;
            }

            case Tokenizer::ROTATE_TOKEN:
            {
                Vector3Dd localVector;
                PrimitiveParser::parseVector(&localVector, ctx);
                if (containerShape == nullptr) {
                    containerShape = SceneBuilder::wrap(container);
                }
                containerShape->rotateOwnerOnly(&localVector);
                break;
            }

            case Tokenizer::SCALE_TOKEN:
            {
                Vector3Dd localVector;
                PrimitiveParser::parseVector(&localVector, ctx);
                if (containerShape == nullptr) {
                    containerShape = SceneBuilder::wrap(container);
                }
                containerShape->scaleOwnerOnly(&localVector);
                break;
            }

            case Tokenizer::INVERSE_TOKEN:
                if (containerShape == nullptr) {
                    containerShape = SceneBuilder::wrap(container);
                }
                containerShape->invert();
                break;

            default:
                ParseErrorReporter::parseError(Tokenizer::RIGHT_CURLY_TOKEN, ctx);
                break;
            }
        }
    }

    if (containerShape == nullptr) {
        containerShape = SceneBuilder::wrap(container);
    }
    return containerShape;
}
