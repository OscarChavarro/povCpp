#include <map>
#include <string>
#include <gtest/gtest.h>
#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.h"

namespace {

const char *const SCENES = VITRAL_REPOSITORY_ROOT "/etc/geometry/vrml";

/// Files of the test machine, as the applications will give them
class FileProvider : public WrlResourceProvider {
  public:
    PersistenceElement *open(const java::String &url) override
    {
        return FilePersistenceElement::open(url.c_str(), FilePersistenceElement::OPEN_READ);
    }
};

/// Texts in memory, by URL
class MemoryProvider : public WrlResourceProvider {
  private:
    std::map<std::string, std::string> files;

  public:
    void put(const std::string &url, const std::string &text)
    {
        files[url] = text;
    }

    PersistenceElement *open(const java::String &url) override
    {
        std::map<std::string, std::string>::const_iterator found = files.find(url.c_str());
        if ( found == files.end() ) {
            return nullptr;
        }
        return FilePersistenceElement::ofBytes(
            reinterpret_cast<const unsigned char *>(found->second.data()), static_cast<int>(found->second.size()));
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
readText(const std::string &text)
{
    java::ArrayList<WrlDiagnostic> diagnostics;
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(
        reinterpret_cast<const unsigned char *>(text.data()), static_cast<int>(text.size()));
    WrlDocument *document = ReaderWrl::readDocument(source, &diagnostics);
    delete source;
    EXPECT_NE(document, nullptr) << diagnosticsText(diagnostics);
    EXPECT_FALSE(ReaderWrl::hasErrors(diagnostics)) << diagnosticsText(diagnostics);
    return document;
}

std::string
write(const WrlDocument &document)
{
    java::ByteArrayOutputStream output;
    FilePersistenceElement *target = new FilePersistenceElement(&output);
    EXPECT_TRUE(WriterWrl::writeDocument(document, target));
    delete target;
    return std::string(reinterpret_cast<const char *>(output.toByteArray()), output.size());
}

const WrlNode *
child(const WrlNode *node, const char *field, int index = 0)
{
    WrlFieldValue value = node->getValue(field);
    return index < value.getNodeCount() ? value.getNode(index) : nullptr;
}

/// diffuseColor of Shape.appearance.material
WrlFieldValue
diffuseOf(const WrlNode *shape)
{
    return child(child(shape, "appearance"), "material")->getValue("diffuseColor");
}

void
expectNumbers(const WrlFieldValue &value, double a, double b, double c)
{
    ASSERT_EQ(value.getNumberCount(), 3);
    EXPECT_EQ(value.getNumber(0), a);
    EXPECT_EQ(value.getNumber(1), b);
    EXPECT_EQ(value.getNumber(2), c);
}

}

TEST(WrlPrototypeExpanderTest, ResolvesUrlsAgainstTheNamingFile)
{
    EXPECT_TRUE(WrlResourceProvider::resolve("lib.wrl#Pillar", "scenes/main.wrl").equals("scenes/lib.wrl"));
    EXPECT_TRUE(WrlResourceProvider::resolve("lib.wrl", "main.wrl").equals("lib.wrl"));
    EXPECT_TRUE(WrlResourceProvider::resolve("http://host/lib.wrl#X", "a/b.wrl").equals("http://host/lib.wrl"));
    EXPECT_TRUE(WrlResourceProvider::resolve("/root/lib.wrl", "a/b.wrl").equals("/root/lib.wrl"));
    EXPECT_TRUE(WrlResourceProvider::resolve("#Local", "a/b.wrl").equals("a/b.wrl"));
    EXPECT_TRUE(WrlResourceProvider::getFragment("lib.wrl#Pillar").equals("Pillar"));
    EXPECT_TRUE(WrlResourceProvider::getFragment("lib.wrl").isEmpty());
}

/// The expectations written in the comment of etc/geometry/vrml/prototypes.wrl
TEST(WrlPrototypeExpanderTest, ExpandsThePrototypesScene)
{
    std::string url = std::string(SCENES) + "/prototypes.wrl";
    FilePersistenceElement *source = FilePersistenceElement::open(url.c_str(), FilePersistenceElement::OPEN_READ);
    ASSERT_NE(source, nullptr);
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *document = ReaderWrl::readDocument(source, &diagnostics);
    delete source;
    ASSERT_NE(document, nullptr) << diagnosticsText(diagnostics);

    FileProvider provider;
    WrlDocument *expanded = WrlPrototypeExpander::expand(*document, url.c_str(), &provider, &diagnostics);
    delete document;
    ASSERT_NE(expanded, nullptr);
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    EXPECT_EQ(expanded->getPrototypeCount(), 0);
    for ( int i = 0; i < expanded->getNodeCount(); i++ ) {
        EXPECT_TRUE(expanded->getNode(i)->getType()->isBuiltIn()) << expanded->getNode(i)->getTypeName().c_str();
    }

    java::ArrayList<const WrlNode *> roots = expanded->getRootNodes();
    ASSERT_EQ(roots.size(), 6);

    const WrlNode *redBox = child(roots.get(1), "children");
    ASSERT_NE(redBox, nullptr);
    EXPECT_TRUE(redBox->getTypeName().equals("Shape"));
    expectNumbers(diffuseOf(redBox), 1, 0, 0);
    expectNumbers(child(redBox, "geometry")->getValue("size"), 1, 1, 1);

    const WrlNode *blueBox = child(roots.get(2), "children");
    expectNumbers(diffuseOf(blueBox), 0, 0, 1);
    expectNumbers(child(blueBox, "geometry")->getValue("size"), 2, 1, 1);

    const WrlNode *pair = child(roots.get(3), "children");
    ASSERT_TRUE(pair->getTypeName().equals("Group"));
    const WrlNode *left = child(child(pair, "children", 0), "children");
    const WrlNode *right = child(child(pair, "children", 1), "children");
    EXPECT_EQ(child(left, "appearance"), child(right, "appearance"));
    expectNumbers(diffuseOf(left), 1, 0.5, 0);
    EXPECT_TRUE(child(left, "geometry")->getTypeName().equals("Sphere"));

    const WrlNode *chain = roots.get(4);
    ASSERT_TRUE(chain->getTypeName().equals("Transform"));
    expectNumbers(chain->getValue("translation"), 5, 0, 0);
    const WrlNode *cone = child(chain, "children");
    EXPECT_TRUE(child(cone, "geometry")->getTypeName().equals("Cone"));
    expectNumbers(diffuseOf(cone), 0, 1, 0);

    const WrlNode *pillar = child(roots.get(5), "children");
    ASSERT_NE(pillar, nullptr);
    const WrlNode *cylinder = child(pillar, "geometry");
    EXPECT_TRUE(cylinder->getTypeName().equals("Cylinder"));
    EXPECT_EQ(cylinder->getValue("height").getNumber(0), 3.0);
    EXPECT_EQ(cylinder->getValue("radius").getNumber(0), 0.3);
    expectNumbers(diffuseOf(pillar), 1, 1, 0);

    // The copies of a PROTO body repeat its DEF names; the writer makes them unique
    std::string text = write(*expanded);
    EXPECT_NE(text.find("DEF boxMaterial Material"), std::string::npos) << text;
    EXPECT_NE(text.find("DEF boxMaterial_2 Material"), std::string::npos) << text;
    EXPECT_EQ(text.find("PROTO"), std::string::npos) << text;
    WrlDocument *again = readText(text);
    EXPECT_EQ(write(*again), text);
    delete again;
    delete expanded;
}

TEST(WrlPrototypeExpanderTest, KeepsNamesRoutesAndScriptValues)
{
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "PROTO Mover [ field SFFloat speed 2 eventIn SFVec3f moveTo exposedField SFColor tint 1 1 1 ] {\n"
        "  Transform {\n"
        "    set_translation IS moveTo\n"
        "    children [\n"
        "      Shape { appearance Appearance { material Material { diffuseColor IS tint } } }\n"
        "      DEF logic Script { field SFFloat speed IS speed eventIn SFVec3f moveTo IS moveTo }\n"
        "    ]\n"
        "  }\n"
        "}\n"
        "DEF clock TimeSensor { }\n"
        "DEF path PositionInterpolator { }\n"
        "DEF ball Mover { speed 3 }\n"
        "ROUTE clock.fraction_changed TO path.set_fraction\n"
        "ROUTE path.value_changed TO ball.moveTo\n");
    ASSERT_NE(document, nullptr);
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *expanded = WrlPrototypeExpander::expand(*document, "main.wrl", nullptr, &diagnostics);
    delete document;

    ASSERT_EQ(expanded->getRouteCount(), 1);
    ASSERT_EQ(diagnostics.size(), 1);
    EXPECT_FALSE(diagnostics.get(0).isError());
    EXPECT_EQ(diagnostics.get(0).getLine(), 15);

    java::ArrayList<const WrlNode *> roots = expanded->getRootNodes();
    ASSERT_EQ(roots.size(), 3);
    const WrlNode *ball = roots.get(2);
    EXPECT_TRUE(ball->getTypeName().equals("Transform"));
    EXPECT_TRUE(ball->getDefName().equals("ball"));
    EXPECT_EQ(ball->findField("set_translation"), nullptr);
    expectNumbers(diffuseOf(child(ball, "children", 0)), 1, 1, 1);
    const WrlNode *script = child(ball, "children", 1);
    ASSERT_EQ(script->getInterfaceDeclarationCount(), 2);
    EXPECT_EQ(script->getValue("speed").getNumber(0), 3.0);
    EXPECT_FALSE(script->getInterfaceDeclaration(1).isMapped());
    EXPECT_FALSE(script->getInterfaceDeclaration(1).hasValue());
    delete expanded;
}

TEST(WrlPrototypeExpanderTest, LeavesOutMissingExternalPrototypes)
{
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "EXTERNPROTO Gone [ field SFFloat size ] [ \"missing.wrl#Gone\" \"urn:nowhere\" ]\n"
        "Group { children [ Gone { size 2 } Shape { } Gone { } ] }\n");
    ASSERT_NE(document, nullptr);
    MemoryProvider provider;
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *expanded = WrlPrototypeExpander::expand(*document, "main.wrl", &provider, &diagnostics);
    delete document;
    const WrlNode *group = expanded->getRootNodes().get(0);
    ASSERT_EQ(group->getValue("children").getNodeCount(), 1);
    EXPECT_TRUE(child(group, "children")->getTypeName().equals("Shape"));
    ASSERT_EQ(diagnostics.size(), 1) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.get(0).getLine(), 3);
    delete expanded;
}

TEST(WrlPrototypeExpanderTest, ResolvesNestedLibrariesAndStopsEndlessOnes)
{
    MemoryProvider provider;
    provider.put("lib/shapes.wrl",
        "#VRML V2.0 utf8\n"
        "EXTERNPROTO Inner [ field SFFloat r ] \"more/inner.wrl\"\n"
        "PROTO Outer [ field SFFloat r 4 ] { Transform { children Inner { r IS r } } }\n");
    provider.put("lib/more/inner.wrl",
        "#VRML V2.0 utf8\n"
        "PROTO Inner [ field SFFloat r 1 ] { Shape { geometry Sphere { radius IS r } } }\n");
    provider.put("lib/loop.wrl",
        "#VRML V2.0 utf8\n"
        "EXTERNPROTO Self [ ] \"loop.wrl#Loop\"\n"
        "PROTO Loop [ ] { Group { children Self { } } }\n");
    WrlDocument *document = readText(
        "#VRML V2.0 utf8\n"
        "EXTERNPROTO Outer [ field SFFloat r ] \"lib/shapes.wrl#Outer\"\n"
        "EXTERNPROTO Loop [ ] \"lib/loop.wrl#Loop\"\n"
        "Outer { }\n"
        "Loop { }\n");
    ASSERT_NE(document, nullptr);
    java::ArrayList<WrlDiagnostic> diagnostics;
    WrlDocument *expanded = WrlPrototypeExpander::expand(*document, "main.wrl", &provider, &diagnostics);
    delete document;
    java::ArrayList<const WrlNode *> roots = expanded->getRootNodes();
    ASSERT_EQ(roots.size(), 2);
    const WrlNode *sphere = child(child(roots.get(0), "children"), "geometry");
    ASSERT_NE(sphere, nullptr);
    EXPECT_EQ(sphere->getValue("radius").getNumber(0), 4.0);
    bool depthError = false;
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        depthError = depthError || diagnostics.get(i).isError();
    }
    EXPECT_TRUE(depthError) << diagnosticsText(diagnostics);
    delete expanded;
}
