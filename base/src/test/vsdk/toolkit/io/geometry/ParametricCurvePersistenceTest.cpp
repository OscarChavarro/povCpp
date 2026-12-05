#include <memory>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "org/w3c/dom/NodeList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/io/XmlException.h"
#include "vsdk/toolkit/io/geometry/ParametricCurvePersistence.h"
#include "XmlTestDocuments.h"

namespace {

java::ArrayList<Vector3Dd> at(std::initializer_list<Vector3Dd> vectors)
{
    java::ArrayList<Vector3Dd> result;
    for ( const Vector3Dd& v : vectors ) {
        result.add(v);
    }
    return result;
}

/// A curve with a point of each number of vectors, and a break
ParametricCurve* curve()
{
    ParametricCurve* curve = new ParametricCurve();
    curve->setApproximationSteps(20);
    curve->addPoint(at({Vector3Dd(0, 0, 0)}), ParametricCurve::CORNER);
    curve->addPoint(at({Vector3Dd(2, 0, 0), Vector3Dd(1, 2, 0)}),
                    ParametricCurve::QUAD);
    curve->addPoint(at({}), ParametricCurve::BREAK);
    curve->addPoint(at({Vector3Dd(0.1, -2.5, 1.0e-7), Vector3Dd(1, 1, 1),
                        Vector3Dd(-3, 0.3, 4)}),
                    ParametricCurve::BEZIER);
    return curve;
}

void expectSameCurve(ParametricCurve& read, ParametricCurve& expected)
{
    EXPECT_EQ(read.getApproximationSteps(), expected.getApproximationSteps());
    ASSERT_EQ(read.getPointSize(), expected.getPointSize());
    for ( int i = 0; i < expected.getPointSize(); i++ ) {
        EXPECT_EQ(read.getPointType(i), expected.getPointType(i));
        const java::ArrayList<Vector3Dd>& a = read.getPointVector(i);
        const java::ArrayList<Vector3Dd>& b = expected.getPointVector(i);
        ASSERT_EQ(a.size(), b.size()) << "point " << i;
        for ( long int j = 0; j < b.size(); j++ ) {
            EXPECT_TRUE(a.get(j) == b.get(j)) << "point " << i;
        }
    }
}

TEST(ParametricCurvePersistenceTest,
     given_curve_when_writing_then_hasAPointElementWithTheVectorsOfEachPoint)
{
    // 1. Arrange
    XmlTestDocuments documents;
    org::w3c::dom::Document* document = documents.newDocument();
    std::unique_ptr<ParametricCurve> written(curve());

    // Action
    org::w3c::dom::Element* element =
        ParametricCurvePersistence::toElement(written.get(), document);
    document->appendChild(element);

    // Assert
    EXPECT_TRUE(element->getNodeName().equals("ParametricCurve"));
    EXPECT_TRUE(element->getAttribute("approximationSteps").equals("20"));
    org::w3c::dom::NodeList points = element->getChildNodes();
    ASSERT_EQ(points.getLength(), 4);
    const char* types[] = {"2", "3", "1", "5"};
    std::vector<std::vector<std::string>> vectors = {
        {"0.0 0.0 0.0"},
        {"2.0 0.0 0.0", "1.0 2.0 0.0"},
        {},
        {"0.1 -2.5 1.0E-7", "1.0 1.0 1.0", "-3.0 0.3 4.0"}};
    for ( int i = 0; i < 4; i++ ) {
        org::w3c::dom::Element* point =
            static_cast<org::w3c::dom::Element*>(points.item(i));
        EXPECT_TRUE(point->getNodeName().equals("Point"));
        EXPECT_TRUE(point->getAttribute("type").equals(types[i]));
        org::w3c::dom::NodeList children = point->getChildNodes();
        ASSERT_EQ(children.getLength(), (int)vectors[i].size());
        for ( int j = 0; j < (int)vectors[i].size(); j++ ) {
            EXPECT_TRUE(children.item(j)->getNodeName().equals("Vector3Dd"));
            EXPECT_EQ(std::string(children.item(j)->getTextContent().c_str()),
                      vectors[i][j]);
        }
    }
}

TEST(ParametricCurvePersistenceTest,
     given_elementJustWritten_when_reading_then_hasTheSameCurve)
{
    // 1. Arrange
    XmlTestDocuments documents;
    org::w3c::dom::Document* document = documents.newDocument();
    std::unique_ptr<ParametricCurve> written(curve());
    org::w3c::dom::Element* element =
        ParametricCurvePersistence::toElement(written.get(), document);
    document->appendChild(element);

    // Action
    std::unique_ptr<ParametricCurve> read(
        ParametricCurvePersistence::nodeToParametricCurve(element));

    // Assert
    expectSameCurve(*read, *written);
}

TEST(ParametricCurvePersistenceTest,
     given_indentedFile_when_reading_then_hasTheSameCurve)
{
    // 1. Arrange
    XmlTestDocuments documents;
    org::w3c::dom::Document* document = documents.newDocument();
    std::unique_ptr<ParametricCurve> written(curve());
    org::w3c::dom::Element* element = documents.throughIndentedText(
        ParametricCurvePersistence::toElement(written.get(), document),
        document);

    // Action
    std::unique_ptr<ParametricCurve> read(
        ParametricCurvePersistence::nodeToParametricCurve(element));

    // Assert
    expectSameCurve(*read, *written);
}

TEST(ParametricCurvePersistenceTest,
     given_fileWithCommentsAndSpaces_when_reading_then_readsItsPoints)
{
    // 1. Arrange
    XmlTestDocuments documents;
    org::w3c::dom::Element* element = documents.parse(
        "<ParametricCurve>\n"
        "  <!-- the first corner -->\n"
        "  <Point type=\" 2 \">\n"
        "    <Vector3Dd>\n      1  2\t3\n    </Vector3Dd>\n"
        "  </Point>\n"
        "  <Point type=\"2\"><Vector3Dd>4 5 6</Vector3Dd></Point>\n"
        "</ParametricCurve>\n");

    // Action
    std::unique_ptr<ParametricCurve> read(
        ParametricCurvePersistence::nodeToParametricCurve(element));

    // Assert
    EXPECT_EQ(read->getApproximationSteps(),
              ParametricCurve().getApproximationSteps());
    ASSERT_EQ(read->getPointSize(), 2);
    ASSERT_EQ(read->getPointVector(0).size(), 1);
    EXPECT_TRUE(read->getPointVector(0).get(0) == Vector3Dd(1, 2, 3));
    ASSERT_EQ(read->getPointVector(1).size(), 1);
    EXPECT_TRUE(read->getPointVector(1).get(0) == Vector3Dd(4, 5, 6));
}

class MalformedCurveTest : public ::testing::TestWithParam<const char*> {};

TEST_P(MalformedCurveTest, given_malformedCurve_when_reading_then_throwsXmlException)
{
    // 1. Arrange
    XmlTestDocuments documents;
    org::w3c::dom::Element* element = documents.parse(GetParam());

    // Action + Assert
    EXPECT_THROW(ParametricCurvePersistence::nodeToParametricCurve(element),
                 XmlException);
}

INSTANTIATE_TEST_SUITE_P(ParametricCurvePersistenceTest, MalformedCurveTest,
    ::testing::Values(
        "<Curve/>",
        "<ParametricCurve approximationSteps=\"many\"/>",
        "<ParametricCurve><Point><Vector3Dd>1 2 3</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"x\"/></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd>1 2</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd>1 2 3 4</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd>1 2 z</Vector3Dd></Point></ParametricCurve>",
        "<ParametricCurve><Point type=\"2\"><Vector3Dd/></Point></ParametricCurve>"));

}
