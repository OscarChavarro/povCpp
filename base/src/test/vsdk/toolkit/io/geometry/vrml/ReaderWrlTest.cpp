#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlBuiltInNodeTypes.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlParser.h"

namespace {

const char *const SCENES = VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml";
const char *const SOURCES = VITRAL_REPOSITORY_ROOT "/cpp/base/src/main/vsdk/toolkit/io/geometry/vrml";

/// Files of the test machine
class FileProvider : public WrlResourceProvider {
  public:
    PersistenceElement *open(const java::String &url) override
    {
        return FilePersistenceElement::open(url.c_str(), FilePersistenceElement::OPEN_READ);
    }
};

std::string
diagnosticsText(const java::ArrayList<WrlDiagnostic> &diagnostics)
{
    std::string text;
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        text += diagnostics.get(i).toString().c_str();
        text += "\n";
    }
    return text;
}

WrlDocument *
readText(const std::string &text, java::ArrayList<WrlDiagnostic> *diagnostics)
{
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(
        reinterpret_cast<const unsigned char *>(text.data()), static_cast<int>(text.size()));
    WrlDocument *document = ReaderWrl::readDocument(source, diagnostics);
    delete source;
    return document;
}

WrlDocument *
readFile(const std::string &path, java::ArrayList<WrlDiagnostic> *diagnostics)
{
    FilePersistenceElement *source = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( source == nullptr ) {
        return nullptr;
    }
    WrlDocument *document = ReaderWrl::readDocument(source, diagnostics);
    delete source;
    return document;
}

std::string
readBytes(const std::string &path)
{
    FilePersistenceElement *source = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    std::string text;
    if ( source == nullptr ) {
        return text;
    }
    int value = 0;
    while ( source->readUInt8(&value) == PERSISTENCE_OK ) {
        text += static_cast<char>(value);
    }
    delete source;
    return text;
}

std::string
write(const WrlDocument &document, int significantDigits = 0)
{
    java::ByteArrayOutputStream output;
    FilePersistenceElement *target = new FilePersistenceElement(&output);
    EXPECT_TRUE(WriterWrl::writeDocument(document, target, significantDigits));
    delete target;
    return std::string(reinterpret_cast<const char *>(output.toByteArray()), output.size());
}

std::vector<std::string>
filesIn(const std::string &directory, const char *extension)
{
    java::ArrayList<java::String> names = java::File(directory.c_str()).list();
    std::vector<std::string> files;
    for ( long i = 0; i < names.size(); i++ ) {
        std::string name = names.get(i).c_str();
        std::string suffix = extension;
        if ( name.size() > suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0 ) {
            files.push_back(directory + "/" + name);
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

/// Writes, reads back and writes again: the two texts are the same
void
expectStableRoundTrip(const WrlDocument &document, const std::string &name)
{
    std::string first = write(document);
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *again = readText(first, &diagnostics);
    ASSERT_NE(again, nullptr) << name << "\n" << diagnosticsText(diagnostics) << first;
    EXPECT_FALSE(ReaderWrl::hasErrors(diagnostics)) << name << "\n" << diagnosticsText(diagnostics) << first;
    EXPECT_EQ(write(*again), first) << name;
    EXPECT_EQ(again->getNodeCount(), document.getNodeCount()) << name;
    delete again;
}

}

TEST(ReaderWrlTest, BuiltInTableHasEveryVrml97NodeType)
{
    EXPECT_EQ(WrlBuiltInNodeTypes::getCount(), 54);
    const WrlNodeType *extrusion = WrlBuiltInNodeTypes::find("Extrusion");
    ASSERT_NE(extrusion, nullptr);
    const WrlFieldDeclaration *crossSection = extrusion->findDeclaration("crossSection");
    ASSERT_NE(crossSection, nullptr);
    EXPECT_EQ(crossSection->getType(), WRL_MFVEC2F);
    EXPECT_EQ(crossSection->getValue().getValueCount(), 5);
    const WrlNodeType *navigation = WrlBuiltInNodeTypes::find("NavigationInfo");
    ASSERT_NE(navigation, nullptr);
    EXPECT_EQ(navigation->findDeclaration("type")->getValue().getStringCount(), 2);
    EXPECT_TRUE(navigation->findDeclaration("type")->getValue().getString(0).equals("WALK"));
    const WrlNodeType *shape = WrlBuiltInNodeTypes::find("Shape");
    ASSERT_NE(shape, nullptr);
    EXPECT_EQ(shape->getDeclarationCount(), 2);
    EXPECT_TRUE(WrlBuiltInNodeTypes::find("Script")->isScript());
    EXPECT_EQ(WrlBuiltInNodeTypes::find("Teapot"), nullptr);
    const WrlNodeType *transform = WrlBuiltInNodeTypes::find("Transform");
    ASSERT_NE(transform, nullptr);
    EXPECT_NE(transform->findEventIn("set_translation"), nullptr);
    EXPECT_NE(transform->findEventIn("addChildren"), nullptr);
    EXPECT_NE(transform->findEventOut("translation_changed"), nullptr);
    EXPECT_EQ(transform->findEventOut("bboxSize"), nullptr);
}

TEST(ReaderWrlTest, ReadsValuesDefaultsAndDefUse)
{
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "DEF ball Transform { translation 1,2 3 children [ Shape { geometry Sphere { radius 2.5 } } ] }\n"
        "Transform { children USE ball }\n",
        &diagnostics);
    ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.size(), 0);
    java::ArrayList<const WrlNode *> roots = document->getRootNodes();
    ASSERT_EQ(roots.size(), 2);
    const WrlNode *ball = roots.get(0);
    EXPECT_TRUE(ball->getDefName().equals("ball"));
    WrlFieldValue translation = ball->getValue("translation");
    ASSERT_EQ(translation.getNumberCount(), 3);
    EXPECT_EQ(translation.getNumber(2), 3.0);
    WrlFieldValue scale = ball->getValue("scale");
    ASSERT_EQ(scale.getNumberCount(), 3);
    EXPECT_EQ(scale.getNumber(0), 1.0);
    const WrlNode *shape = ball->getValue("children").getNode(0);
    const WrlNode *sphere = shape->getValue("geometry").getNode(0);
    EXPECT_EQ(sphere->getValue("radius").getNumber(0), 2.5);
    EXPECT_EQ(roots.get(1)->getValue("children").getNode(0), ball);
    delete document;
}

TEST(ReaderWrlTest, ConvertsNumbersAsAnnexA)
{
    double value = 0.0;
    EXPECT_TRUE(_WrlParser::convertNumber("0x1F", true, &value));
    EXPECT_EQ(value, 31.0);
    EXPECT_TRUE(_WrlParser::convertNumber("-12", true, &value));
    EXPECT_EQ(value, -12.0);
    EXPECT_FALSE(_WrlParser::convertNumber("1.5", true, &value));
    EXPECT_TRUE(_WrlParser::convertNumber(".5e+1", false, &value));
    EXPECT_EQ(value, 5.0);
    EXPECT_TRUE(_WrlParser::convertNumber("7.", false, &value));
    EXPECT_EQ(value, 7.0);
    EXPECT_FALSE(_WrlParser::convertNumber("1e", false, &value));
    EXPECT_FALSE(_WrlParser::convertNumber("-", false, &value));
    EXPECT_FALSE(_WrlParser::convertNumber("1.2.3", false, &value));
    EXPECT_TRUE(WriterWrl::formatNumber(10.0, 0).equals("10"));
    EXPECT_TRUE(WriterWrl::formatNumber(0.1, 0).equals("0.1"));
    EXPECT_TRUE(WriterWrl::formatNumber(1.0e7, 0).equals("1E7"));
    EXPECT_TRUE(WriterWrl::formatNumber(1.0 / 3.0, 4).equals("0.3333"));
}

TEST(ReaderWrlTest, ReadsAndRewritesEveryTestScene)
{
    std::vector<std::string> files = filesIn(SCENES, ".wrl");
    ASSERT_GE(files.size(), 15u);
    for ( const std::string &file : files ) {
        java::ArrayList<WrlDiagnostic> diagnostics;
        WrlDocument *document = readFile(file, &diagnostics);
        ASSERT_NE(document, nullptr) << file << "\n" << diagnosticsText(diagnostics);
        EXPECT_FALSE(ReaderWrl::hasErrors(diagnostics)) << file << "\n" << diagnosticsText(diagnostics);
        expectStableRoundTrip(*document, file);
        delete document;
    }
}

/// Each file says, in a comment `# expect-error: line N: text`, the line and the start of its first error
TEST(ReaderWrlTest, ReportsTheExpectedErrorOfEachErrorScene)
{
    std::vector<std::string> files = filesIn(std::string(SCENES) + "/errors", ".wrl");
    ASSERT_GE(files.size(), 15u);
    for ( const std::string &file : files ) {
        std::string text = readBytes(file);
        const std::string marker = "# expect-error: line ";
        size_t at = text.find(marker);
        ASSERT_NE(at, std::string::npos) << file;
        size_t lineEnd = text.find('\n', at);
        std::string expectation = text.substr(at + marker.size(), lineEnd - at - marker.size());
        int line = std::atoi(expectation.c_str());
        std::string message = expectation.substr(expectation.find(": ") + 2);
        size_t comment = message.find(" (");
        if ( comment != std::string::npos ) {
            message = message.substr(0, comment);
        }

        java::ArrayList<WrlDiagnostic> diagnostics;
        WrlDocument *document = readText(text, &diagnostics);
        delete document;
        const WrlDiagnostic *first = nullptr;
        for ( long i = 0; i < diagnostics.size() && first == nullptr; i++ ) {
            if ( diagnostics.get(i).isError() ) {
                first = &diagnostics.get(i);
            }
        }
        ASSERT_NE(first, nullptr) << file;
        EXPECT_EQ(first->getLine(), line) << file << "\n" << diagnosticsText(diagnostics);
        EXPECT_EQ(std::string(first->getMessage().c_str()).compare(0, message.size(), message), 0)
            << file << "\nexpected: " << message << "\n" << diagnosticsText(diagnostics);
    }
}

TEST(ReaderWrlTest, KeepsPrototypesRoutesAndScripts)
{
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "PROTO Ball [ field SFFloat size 1 eventIn SFVec3f moveTo ] {\n"
        "  DEF place Transform { set_translation IS moveTo children Shape { geometry Sphere { radius IS size } } }\n"
        "}\n"
        "DEF clock TimeSensor { loop TRUE }\n"
        "DEF mover PositionInterpolator { key [ 0 1 ] keyValue [ 0 0 0, 1 0 0 ] }\n"
        "DEF ball Ball { size 2 }\n"
        "DEF logic Script { eventIn SFFloat tick field SFNode target USE ball url \"javascript: function tick(v) {}\" }\n"
        "ROUTE clock.fraction_changed TO mover.set_fraction\n"
        "ROUTE mover.value_changed TO ball.moveTo\n",
        &diagnostics);
    ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    EXPECT_EQ(document->getPrototypeCount(), 1);
    EXPECT_EQ(document->getRouteCount(), 2);
    const WrlPrototype *ball = document->getPrototype(0);
    ASSERT_NE(ball->getFirstNode(), nullptr);
    EXPECT_TRUE(ball->getFirstNode()->getTypeName().equals("Transform"));
    java::ArrayList<const WrlNode *> roots = document->getRootNodes();
    ASSERT_EQ(roots.size(), 4);
    EXPECT_EQ(roots.get(2)->getType(), ball->getNodeType());
    EXPECT_EQ(roots.get(2)->getValue("size").getNumber(0), 2.0);
    const WrlNode *script = roots.get(3);
    EXPECT_EQ(script->getInterfaceDeclarationCount(), 2);
    EXPECT_EQ(script->getValue("target").getNode(0), roots.get(2));
    expectStableRoundTrip(*document, "prototypes");
    delete document;
}

TEST(ReaderWrlTest, WritesSharedNodesWithGeneratedNames)
{
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "Group { children [ DEF a Shape { geometry Box { size 1 2 3 } } USE a ] }\n"
        "PixelTexture { image 2 1 3 0xFF0000 0x00FF00 }\n",
        &diagnostics);
    ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);
    std::string text = write(*document);
    EXPECT_NE(text.find("DEF a Shape"), std::string::npos) << text;
    EXPECT_NE(text.find("USE a"), std::string::npos) << text;
    EXPECT_NE(text.find("size 1 2 3"), std::string::npos) << text;
    EXPECT_NE(text.find("0xFF0000 0x00FF00"), std::string::npos) << text;
    delete document;
}

/**
Optional: the examples of Annex D and the NIST conformance files, in the
directory named by VITRAL_VRML_CORPUS (not searched recursively). Each
valid file must round trip, before and after expanding its prototypes
*/
TEST(ReaderWrlTest, ReadsAnExternalCorpusWhenGiven)
{
    const char *corpus = std::getenv("VITRAL_VRML_CORPUS");
    if ( corpus == nullptr ) {
        GTEST_SKIP() << "VITRAL_VRML_CORPUS is not set";
    }
    std::vector<std::string> files = filesIn(corpus, ".wrl");
    int failures = 0;
    for ( const std::string &file : files ) {
        java::ArrayList<WrlDiagnostic> diagnostics;
        WrlDocument *document = readFile(file, &diagnostics);
        if ( document == nullptr || ReaderWrl::hasErrors(diagnostics) ) {
            failures++;
            ADD_FAILURE() << file << "\n" << diagnosticsText(diagnostics);
        }
        if ( document != nullptr ) {
            expectStableRoundTrip(*document, file);
        }
        if ( document != nullptr && !ReaderWrl::hasErrors(diagnostics) ) {
            FileProvider provider;
            java::ArrayList<WrlDiagnostic> expansion;
            WrlDocument *expanded = WrlPrototypeExpander::expand(*document, file.c_str(), &provider, &expansion);
            EXPECT_FALSE(ReaderWrl::hasErrors(expansion)) << file << "\n" << diagnosticsText(expansion);
            expectStableRoundTrip(*expanded, file + " (expanded)");
            delete expanded;
        }
        delete document;
    }
    EXPECT_EQ(failures, 0) << "of " << files.size() << " files";
}

/// The parser reaches data only through PersistenceElement; the file resource adapter performs file I/O.
TEST(ReaderWrlTest, PackageUsesNoFileOrStreamCalls)
{
    const char *const forbidden[] = {
        "fopen", "fclose", "fread", "fwrite", "fprintf", "fscanf", "fgets", "fputs", "FILE *",
        "std::ifstream", "std::ofstream", "std::fstream", "<fstream>", "<iostream>", "java/io/",
        "::open(", " open(", " read(", " write(", " close(", "FilePersistenceElement::open", nullptr
    };
    std::vector<std::string> files = filesIn(SOURCES, ".cpp");
    std::vector<std::string> headers = filesIn(SOURCES, ".h");
    files.insert(files.end(), headers.begin(), headers.end());
    ASSERT_GE(files.size(), 30u);
    for ( const std::string &file : files ) {
        const std::string name = file.substr(file.find_last_of('/') + 1);
        if ( name == "WrlFileResourceProvider.cpp" || name == "WrlFileResourceProvider.h" ) {
            continue;
        }
        std::string text = readBytes(file);
        for ( int i = 0; forbidden[i] != nullptr; i++ ) {
            EXPECT_EQ(text.find(forbidden[i]), std::string::npos) << file << " uses " << forbidden[i];
        }
    }
}
