#include <memory>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.h"
#include "vsdk/toolkit/io/XmlException.h"
#include "vsdk/toolkit/io/geometry/ParametricBiCubicPatchPersistence.h"
#include "XmlTestDocuments.h"

namespace {

void addPoint(ParametricCurve* curve, const Vector3Dd& a, const Vector3Dd& b,
              const Vector3Dd& c)
{
    java::ArrayList<Vector3Dd> point;
    point.add(a);
    point.add(b);
    point.add(c);
    curve->addPoint(point, ParametricCurve::HERMITE);
}

/// The contour of the Ferguson patch created by the scene editor
ParametricCurve* editorContour()
{
    ParametricCurve* contour = new ParametricCurve();
    addPoint(contour, Vector3Dd(0, 0, 0), Vector3Dd(0, -1, 0), Vector3Dd(1, 0, 0));
    addPoint(contour, Vector3Dd(1, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 1, 0));
    addPoint(contour, Vector3Dd(1, 1, 0.4), Vector3Dd(0, 1, 0), Vector3Dd(-1, 0, 0));
    addPoint(contour, Vector3Dd(0, 1, 0), Vector3Dd(-1, 0, 0), Vector3Dd(0, -1, 0));
    return contour;
}

/** A patch that owns its contour, as the read ones. */
class OwnedPatch {
  public:
    std::unique_ptr<ParametricBiCubicPatch> patch;
    std::unique_ptr<ParametricCurve> contour;

    explicit OwnedPatch(ParametricBiCubicPatch* patch) :
        patch(patch), contour(patch->contourCurve) {}
};

OwnedPatch fergusonPatch()
{
    ParametricBiCubicPatch* patch = new ParametricBiCubicPatch();
    patch->buildFergusonPatch(editorContour());
    patch->setApproximationSteps(20);
    return OwnedPatch(patch);
}

Vector3Dd evaluate(ParametricBiCubicPatch& patch, double s, double t)
{
    Vector3Dd p;
    patch.evaluate(p, s, t);
    return p;
}

TEST(ParametricBiCubicPatchPersistenceTest,
     given_fergusonPatch_when_writingAnIndentedFileAndReadingItBack_then_evaluatesTheSame)
{
    // 1. Arrange
    OwnedPatch written = fergusonPatch();
    XmlTestDocuments documents;
    org::w3c::dom::Document* document = documents.newDocument();
    org::w3c::dom::Element* element = documents.throughIndentedText(
        ParametricBiCubicPatchPersistence::toElement(written.patch.get(),
                                                     document),
        document);

    // Action
    OwnedPatch read(
        ParametricBiCubicPatchPersistence::nodeToParametricBiCubicPatch(
            element));

    // Assert
    EXPECT_EQ(read.patch->getType(), (int)ParametricBiCubicPatch::FERGUSON);
    EXPECT_EQ(read.patch->getApproximationSteps(), 20);
    EXPECT_EQ(read.contour->getPointSize(), 4);
    for ( int i = 0; i <= 4; i++ ) {
        for ( int j = 0; j <= 4; j++ ) {
            EXPECT_TRUE(evaluate(*read.patch, i / 4.0, j / 4.0) ==
                        evaluate(*written.patch, i / 4.0, j / 4.0));
        }
    }
}

TEST(ParametricBiCubicPatchPersistenceTest,
     given_patch_when_writing_then_hasItsAttributesAndContour)
{
    // 1. Arrange
    OwnedPatch patch = fergusonPatch();
    XmlTestDocuments documents;
    org::w3c::dom::Document* document = documents.newDocument();

    // Action
    org::w3c::dom::Element* element =
        ParametricBiCubicPatchPersistence::toElement(patch.patch.get(),
                                                     document);
    document->appendChild(element);

    // Assert
    EXPECT_TRUE(element->getNodeName().equals("ParametricBiCubicPatch"));
    EXPECT_TRUE(element->getAttribute("type").equals("7"));
    EXPECT_TRUE(element->getAttribute("approximationSteps").equals("20"));
    EXPECT_EQ(element->getChildNodes().getLength(), 1);
    EXPECT_TRUE(element->getFirstChild()->getNodeName().equals(
        "ParametricCurve"));
}

TEST(ParametricBiCubicPatchPersistenceTest,
     given_patchOfAnotherType_when_reading_then_setsItsContourAndType)
{
    // 1. Arrange
    XmlTestDocuments documents;
    org::w3c::dom::Element* element = documents.parse(
        "<ParametricBiCubicPatch type=\"4\">\n"
        "  <ParametricCurve>\n"
        "    <Point type=\"2\"><Vector3Dd>1 2 3</Vector3Dd></Point>\n"
        "  </ParametricCurve>\n"
        "</ParametricBiCubicPatch>\n");

    // Action
    OwnedPatch read(
        ParametricBiCubicPatchPersistence::nodeToParametricBiCubicPatch(
            element));

    // Assert
    EXPECT_EQ(read.patch->getType(), (int)ParametricCurve::HERMITE);
    EXPECT_EQ(read.patch->getApproximationSteps(),
              ParametricBiCubicPatch().getApproximationSteps());
    ASSERT_EQ(read.contour->getPointVector(0).size(), 1);
    EXPECT_TRUE(read.contour->getPointVector(0).get(0) == Vector3Dd(1, 2, 3));
}

TEST(ParametricBiCubicPatchPersistenceTest,
     given_bezierPatch_when_writing_then_throwsXmlException)
{
    // 1. Arrange
    Vector3Dd points[4][4];
    for ( int i = 0; i < 4; i++ ) {
        for ( int j = 0; j < 4; j++ ) {
            points[i][j] = Vector3Dd(i, j, 0);
        }
    }
    ParametricBiCubicPatch patch;
    patch.buildBezierPatch(points);
    XmlTestDocuments documents;

    // Action + Assert
    EXPECT_THROW(ParametricBiCubicPatchPersistence::toElement(
                     &patch, documents.newDocument()),
                 XmlException);
}

class MalformedPatchTest : public ::testing::TestWithParam<const char*> {};

TEST_P(MalformedPatchTest, given_malformedPatch_when_reading_then_throwsXmlException)
{
    // 1. Arrange
    XmlTestDocuments documents;
    org::w3c::dom::Element* element = documents.parse(GetParam());

    // Action + Assert
    EXPECT_THROW(
        ParametricBiCubicPatchPersistence::nodeToParametricBiCubicPatch(element),
        XmlException);
}

INSTANTIATE_TEST_SUITE_P(ParametricBiCubicPatchPersistenceTest,
    MalformedPatchTest,
    ::testing::Values(
        "<ParametricCurve/>",
        "<ParametricBiCubicPatch><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"x\"><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\" approximationSteps=\"x\"><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\"> </ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\"><ParametricCurve/></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"7\"><ParametricCurve>"
            "<Point type=\"4\"><Vector3Dd>0 0 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd><Vector3Dd>1 0 0</Vector3Dd></Point>"
            "<Point type=\"4\"><Vector3Dd>1 0 0</Vector3Dd><Vector3Dd>1 0 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd></Point>"
            "<Point type=\"4\"><Vector3Dd>1 1 0</Vector3Dd><Vector3Dd>0 1 0</Vector3Dd><Vector3Dd>-1 0 0</Vector3Dd></Point>"
            "<Point type=\"4\"><Vector3Dd>0 1 0</Vector3Dd></Point>"
            "</ParametricCurve></ParametricBiCubicPatch>",
        "<ParametricBiCubicPatch type=\"4\"><ParametricCurve><Point/></ParametricCurve></ParametricBiCubicPatch>"));

}
