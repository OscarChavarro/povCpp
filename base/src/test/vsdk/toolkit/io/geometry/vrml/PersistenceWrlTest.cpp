#include <map>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/PersistenceWrl.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"

namespace {

const double TOLERANCE = 1e-9;
const char *const MAIN_URL = "scenes/main.wrl";

/**
Texts and one-color images in memory, by URL: the tests touch no file. It
remembers every URL it was asked for
*/
class MemoryProvider : public WrlResourceProvider {
  private:
    std::map<std::string, std::string> texts;
    std::map<std::string, std::vector<int> > pictures;

  public:
    std::vector<std::string> opened;
    std::vector<std::string> imagesRead;

    void put(const std::string &url, const std::string &text)
    {
        texts[url] = text;
    }

    /// An image of `rows` rows of one pixel, row 0 at the top, each of the color 0xRRGGBB given
    void putImage(const std::string &url, const std::vector<int> &rows)
    {
        pictures[url] = rows;
    }

    PersistenceElement *open(const java::String &url) override
    {
        opened.push_back(url.c_str());
        std::map<std::string, std::string>::const_iterator found = texts.find(url.c_str());
        if ( found == texts.end() ) {
            return nullptr;
        }
        return FilePersistenceElement::ofBytes(
            reinterpret_cast<const unsigned char *>(found->second.data()), static_cast<int>(found->second.size()));
    }

    Image *readImage(const java::String &url) override
    {
        imagesRead.push_back(url.c_str());
        std::map<std::string, std::vector<int> >::const_iterator found = pictures.find(url.c_str());
        if ( found == pictures.end() ) {
            return nullptr;
        }
        RGBImageUncompressed *image = new RGBImageUncompressed();
        int height = static_cast<int>(found->second.size());
        image->init(1, height);
        for ( int y = 0; y < height; y++ ) {
            int color = found->second[y];
            image->putPixel(0, y, static_cast<char>(color >> 16), static_cast<char>(color >> 8),
                static_cast<char>(color));
        }
        return image;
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

/// Imports the text as the file MAIN_URL
bool
importText(const std::string &text, MemoryProvider *provider, SimpleScene *scene,
    java::ArrayList<WrlDiagnostic> *diagnostics)
{
    FilePersistenceElement *source = FilePersistenceElement::ofBytes(
        reinterpret_cast<const unsigned char *>(text.data()), static_cast<int>(text.size()));
    bool imported = PersistenceWrl::importEnvironment(source, MAIN_URL, provider, scene, diagnostics);
    delete source;
    return imported;
}

/// A VRML point (Y up) in VITRAL coordinates (Z up)
Vector3Dd
zUp(double x, double y, double z)
{
    return Vector3Dd(x, -z, y);
}

void
expectNear(const Vector3Dd &a, const Vector3Dd &b)
{
    EXPECT_NEAR(a.x(), b.x(), TOLERANCE);
    EXPECT_NEAR(a.y(), b.y(), TOLERANCE);
    EXPECT_NEAR(a.z(), b.z(), TOLERANCE);
}

int
colorAt(const Image *image, int x, int y)
{
    RGBPixel pixel;
    image->getPixelRgb(x, y, &pixel);
    return static_cast<unsigned char>(pixel.r) << 16 | static_cast<unsigned char>(pixel.g) << 8 |
        static_cast<unsigned char>(pixel.b);
}

bool
contains(const std::vector<std::string> &urls, const std::string &url)
{
    for ( size_t i = 0; i < urls.size(); i++ ) {
        if ( urls[i] == url ) {
            return true;
        }
    }
    return false;
}

} // namespace

TEST(PersistenceWrlTest, ImportsInlinesInPlaceWithTheirOwnBaseUrls)
{
    MemoryProvider provider;
    provider.put("scenes/parts/child.wrl",
        "#VRML V2.0 utf8\n"
        "Transform { translation 0 2 0 children [\n"
        "  Shape { geometry Box { } }\n"
        "  Inline { url \"grandChild.wrl\" }\n"
        "] }\n");
    provider.put("scenes/parts/grandChild.wrl", "#VRML V2.0 utf8\nShape { geometry Sphere { } }\n");
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Transform { translation 1 0 0 children Inline { url \"parts/child.wrl\" } }\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    ASSERT_EQ(scene.getSimpleBodies().size(), 2);
    EXPECT_NE(dynamic_cast<Box *>(scene.getSimpleBodies().get(0)->getGeometry()), nullptr);
    EXPECT_NE(dynamic_cast<Sphere *>(scene.getSimpleBodies().get(1)->getGeometry()), nullptr);
    for ( long i = 0; i < 2; i++ ) {
        expectNear(scene.getSimpleBodies().get(i)->getAffinePlacement().multiply(Vector3Dd(0, 0, 0)),
            zUp(1, 2, 0));
    }
    EXPECT_TRUE(contains(provider.opened, "scenes/parts/grandChild.wrl"));
}

TEST(PersistenceWrlTest, InlineTriesItsUrlsInOrderAndReportsWhenNoneOpens)
{
    MemoryProvider provider;
    provider.put("scenes/second.wrl", "#VRML V2.0 utf8\nShape { geometry Box { } }\n");
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Inline { url [ \"first.wrl\" \"second.wrl\" ] }\n"
        "Inline { url \"missing.wrl\" }\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(scene.getSimpleBodies().size(), 1);
    ASSERT_EQ(diagnostics.size(), 1) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.get(0).getLine(), 3);
    EXPECT_FALSE(diagnostics.get(0).isError());
}

TEST(PersistenceWrlTest, InlineThatIncludesItselfIsReportedOnce)
{
    MemoryProvider provider;
    provider.put("scenes/loop.wrl",
        "#VRML V2.0 utf8\n"
        "Shape { geometry Box { } }\n"
        "Inline { url \"main.wrl\" }\n");
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText("#VRML V2.0 utf8\n\nInline { url \"loop.wrl\" }\n", &provider, &scene, &diagnostics));
    EXPECT_EQ(scene.getSimpleBodies().size(), 1);
    ASSERT_EQ(diagnostics.size(), 1) << diagnosticsText(diagnostics);
    // On the line of the outer Inline, with the file and line of the inner one
    EXPECT_EQ(diagnostics.get(0).getLine(), 3);
    std::string message = diagnostics.get(0).getMessage().c_str();
    EXPECT_NE(message.find("scenes/loop.wrl\", line 3"), std::string::npos) << message;
    EXPECT_NE(message.find("includes itself"), std::string::npos) << message;
}

TEST(PersistenceWrlTest, InlineWithAnErrorGivesWayToItsNextUrl)
{
    MemoryProvider provider;
    provider.put("scenes/broken.wrl", "#VRML V2.0 utf8\nShape {\n  geometry Box { size 1 1 }\n}\n");
    provider.put("scenes/notVrml.x3d", "<?xml version=\"1.0\"?>\n<X3D/>\n");
    provider.put("scenes/good.wrl", "#VRML V2.0 utf8\nShape { geometry Box { } }\n");
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Shape { geometry Sphere { } }\n"
        "Inline { url [ \"broken.wrl\" \"notVrml.x3d\" ] }\n"
        "Inline { url [ \"notVrml.x3d\" \"good.wrl\" ] }\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(scene.getSimpleBodies().size(), 2);
    std::string text = diagnosticsText(diagnostics);
    ASSERT_EQ(diagnostics.size(), 4) << text;
    int lines[] = { 3, 3, 3, 4 };
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        EXPECT_EQ(diagnostics.get(i).getLine(), lines[i]) << text;
        EXPECT_FALSE(diagnostics.get(i).isError());
    }
    EXPECT_NE(text.find("\"scenes/broken.wrl\" is not read as VRML 97 (line 3: error"), std::string::npos) << text;
    EXPECT_NE(text.find("none of its URLs can be read"), std::string::npos) << text;
}

TEST(PersistenceWrlTest, ExternProtoComesFromTheProvider)
{
    MemoryProvider provider;
    provider.put("scenes/library.wrl",
        "#VRML V2.0 utf8\n"
        "PROTO Ball [ field SFFloat size 1 ] { Shape { geometry Sphere { radius IS size } } }\n");
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "EXTERNPROTO Ball [ field SFFloat size ] \"library.wrl#Ball\"\n"
        "Ball { size 3 }\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    ASSERT_EQ(scene.getSimpleBodies().size(), 1);
    Sphere *sphere = dynamic_cast<Sphere *>(scene.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(sphere, nullptr);
    EXPECT_NEAR(sphere->getRadius(), 3.0, TOLERANCE);
}

TEST(PersistenceWrlTest, ImageTextureComesFromTheProviderWithItsTopRowUp)
{
    MemoryProvider provider;
    // Row 0, the top of the picture, is red; row 1 is blue
    provider.putImage("scenes/textures/two.png", std::vector<int>{ 0xFF0000, 0x0000FF });
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Shape {\n"
        "  appearance Appearance {\n"
        "    material Material { }\n"
        "    texture ImageTexture { url [ \"none.png\" \"textures/two.png\" ] }\n"
        "  }\n"
        "  geometry Sphere { }\n"
        "}\n"
        "Shape {\n"
        "  appearance Appearance { material Material { } texture ImageTexture { url \"missing.png\" } }\n"
        "  geometry Sphere { }\n"
        "}\n",
        &provider, &scene, &diagnostics));
    ASSERT_EQ(scene.getSimpleBodies().size(), 2);
    Image *texture = scene.getSimpleBodies().get(0)->getTexture();
    ASSERT_NE(texture, nullptr);
    EXPECT_EQ(scene.getImages().size(), 1);
    // As decoded: VITRAL images keep the top row of the picture first (the
    // shaders sample row 0 at v = 1, the top of a VRML texture)
    EXPECT_EQ(colorAt(texture, 0, 0), 0xFF0000);
    EXPECT_EQ(colorAt(texture, 0, 1), 0x0000FF);
    EXPECT_EQ(scene.getSimpleBodies().get(1)->getTexture(), nullptr);
    ASSERT_EQ(diagnostics.size(), 1) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.get(0).getLine(), 10);
    EXPECT_TRUE(contains(provider.imagesRead, "scenes/none.png"));
    EXPECT_TRUE(contains(provider.imagesRead, "scenes/textures/two.png"));
}

TEST(PersistenceWrlTest, PanoramaBecomesACubemapWithTheFacesOfTheSameName)
{
    MemoryProvider provider;
    const char *const names[] = { "front", "right", "back", "left", "bottom", "top" };
    for ( int i = 0; i < 6; i++ ) {
        provider.putImage(std::string("scenes/") + names[i] + ".png", std::vector<int>{ 0x101010 * (i + 1) });
    }
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Background {\n"
        "  frontUrl \"front.png\" backUrl \"back.png\" leftUrl \"left.png\"\n"
        "  rightUrl \"right.png\" topUrl \"top.png\" bottomUrl \"bottom.png\"\n"
        "}\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    CubemapBackground *cubemap = dynamic_cast<CubemapBackground *>(scene.getActiveBackground());
    ASSERT_NE(cubemap, nullptr);
    EXPECT_EQ(scene.getImages().size(), 6);
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(colorAt(cubemap->getImages()[i], 0, 0), 0x101010 * (i + 1)) << names[i];
    }
    // VRML directions see the faces of their names
    const double directions[6][3] = { { 0, 0, -1 }, { 1, 0, 0 }, { 0, 0, 1 }, { -1, 0, 0 }, { 0, -1, 0 }, { 0, 1, 0 } };
    for ( int i = 0; i < 6; i++ ) {
        ColorRgb color = cubemap->colorInDireccion(zUp(directions[i][0], directions[i][1], directions[i][2]));
        EXPECT_NEAR(color.r(), 0x10 * (i + 1) / 255.0, 1e-6) << names[i];
    }
}

TEST(PersistenceWrlTest, IncompletePanoramaGivesTheSkyColor)
{
    MemoryProvider provider;
    provider.putImage("scenes/front.png", std::vector<int>{ 0xFFFFFF });
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Background {\n"
        "  skyColor 0.2 0.4 0.6\n"
        "  frontUrl \"front.png\" backUrl \"front.png\" leftUrl \"front.png\"\n"
        "  rightUrl \"front.png\" topUrl \"front.png\" bottomUrl \"missing.png\"\n"
        "}\n",
        &provider, &scene, &diagnostics));
    SimpleBackground *background = dynamic_cast<SimpleBackground *>(scene.getActiveBackground());
    ASSERT_NE(background, nullptr);
    EXPECT_NEAR(background->colorInDireccion(Vector3Dd(0, 0, 1)).g(), 0.4, TOLERANCE);
    EXPECT_EQ(scene.getImages().size(), 0);
    ASSERT_EQ(diagnostics.size(), 1) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.get(0).getLine(), 2);
}

TEST(PersistenceWrlTest, DocumentWithAnErrorLeavesTheSceneAsItWas)
{
    MemoryProvider provider;
    const char *const texts[] = {
        "#VRML V2.0 utf8\nShape { geometry Box { size 1 1 } }\n",
        "#VRML V2.0 utf8\nShape { geometry Box { } }\nUnknownNode { }\n"
    };
    for ( int i = 0; i < 2; i++ ) {
        SimpleScene scene;
        java::ArrayList<WrlDiagnostic> diagnostics;
        EXPECT_FALSE(importText(texts[i], &provider, &scene, &diagnostics)) << i;
        EXPECT_EQ(scene.getSimpleBodies().size(), 0) << i;
        EXPECT_TRUE(diagnostics.size() > 0 && diagnostics.get(0).isError()) << diagnosticsText(diagnostics);
    }
}

TEST(PersistenceWrlTest, ExportedSceneImportsBack)
{
    MemoryProvider provider;
    SimpleScene original;
    java::ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Transform { translation 1 2 3 children Shape { geometry Sphere { radius 2 } } }\n",
        &provider, &original, &diagnostics));

    java::ByteArrayOutputStream output;
    FilePersistenceElement *destination = new FilePersistenceElement(&output);
    ASSERT_TRUE(PersistenceWrl::exportEnvironment(destination, original, WrlExportConfiguration(), &diagnostics));
    delete destination;
    std::string text(reinterpret_cast<const char *>(output.toByteArray()), output.size());

    SimpleScene copy;
    ASSERT_TRUE(importText(text, &provider, &copy, &diagnostics)) << text;
    EXPECT_EQ(diagnostics.size(), 0) << diagnosticsText(diagnostics);
    ASSERT_EQ(copy.getSimpleBodies().size(), 1);
    Sphere *sphere = dynamic_cast<Sphere *>(copy.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(sphere, nullptr);
    EXPECT_NEAR(sphere->getRadius(), 2.0, TOLERANCE);
    expectNear(copy.getSimpleBodies().get(0)->getAffinePlacement().multiply(Vector3Dd(0, 0, 0)), zUp(1, 2, 3));
    EXPECT_TRUE(provider.opened.empty());
}

TEST(PersistenceWrlTest, ShapeUnderAZeroScaleIsLeftOutAndReported)
{
    MemoryProvider provider;
    SimpleScene scene;
    java::ArrayList<WrlDiagnostic> diagnostics;
    ASSERT_TRUE(importText(
        "#VRML V2.0 utf8\n"
        "Transform { scale 0 1 1 children\n"
        "  Shape { geometry Box { } }\n"
        "}\n"
        "Shape { geometry Sphere { } }\n",
        &provider, &scene, &diagnostics));
    EXPECT_EQ(scene.getSimpleBodies().size(), 1);
    ASSERT_EQ(diagnostics.size(), 1) << diagnosticsText(diagnostics);
    EXPECT_EQ(diagnostics.get(0).getLine(), 3);
}
