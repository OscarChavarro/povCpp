#include "java/io/BufferedReader.h"
#include "java/io/File.h"
#include "java/io/FileReader.h"
#include "java/lang/Float.h"
#include "java/lang/NumberFormatException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjLines.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjMaterialLibrary.h"

static SimpleMaterial newMaterial(const java::String& name)
{
    return SimpleMaterial().withDoubleSided(false).withName(name);
}

static double number(const java::ArrayList<java::String>& tokens, int at,
                     const java::String& line)
{
    java::String text = _ReaderObjLines::token(tokens, at, line);
    try {
        return java::Float::parseFloat(text);
    }
    catch ( const java::NumberFormatException& ) {
        throw _ReaderObjLines::malformed(line);
    }
}

static ColorRgb color(const java::ArrayList<java::String>& tokens, const java::String& line)
{
    double r = number(tokens, 1, line);
    double g = number(tokens, 2, line);
    double b = number(tokens, 3, line);
    return ColorRgb(r, g, b);
}

/** The material with the property of the line, when it is one. */
static SimpleMaterial withProperty(const SimpleMaterial& material,
                                   const java::ArrayList<java::String>& tokens,
                                   const java::String& line)
{
    const java::String& keyword = tokens.get(0);
    if ( keyword.equals("Ns") ) {
        return material.withPhongExponent(number(tokens, 1, line));
    }
    if ( keyword.equals("d") ) {
        return material.withOpacity(number(tokens, 1, line));
    }
    if ( keyword.equals("Tr") ) {
        return material.withOpacity(1.0 - number(tokens, 1, line));
    }
    if ( keyword.equals("Kd") ) {
        return material.withDiffuse(color(tokens, line));
    }
    if ( keyword.equals("Ka") ) {
        return material.withAmbient(color(tokens, line));
    }
    if ( keyword.equals("Ks") ) {
        return material.withSpecular(color(tokens, line));
    }
    if ( keyword.equals("Ke") ) {
        return material.withEmission(color(tokens, line));
    }
    if ( keyword.equals("Kt") || keyword.equals("Tf") ) {
        return material.withTransmittance(color(tokens, line));
    }
    if ( keyword.equals("Ni") ) {
        return material.withIndexOfRefraction(number(tokens, 1, line));
    }
    // illum, texture maps and comments are not used
    return material;
}

_ReaderObjMaterialLibrary _ReaderObjMaterialLibrary::read(const java::String& path)
{
    _ReaderObjMaterialLibrary library;
    java::File file(path);
    if ( !file.isFile() || !file.canRead() ) {
        return library;
    }
    java::FileReader fileReader(file);
    java::BufferedReader input(&fileReader);
    SimpleMaterial material = newMaterial("default");
    // The default material is defined by its lines, a named one by its
    // newmtl line
    bool defined = false;
    java::String line;
    while ( input.readLine(line) ) {
        java::ArrayList<java::String> tokens = _ReaderObjLines::tokens(line);
        if ( tokens.size() == 0 ) {
            continue;
        }
        if ( tokens.get(0).equals("newmtl") ) {
            if ( defined ) {
                library.put(material);
            }
            material = newMaterial(_ReaderObjLines::token(tokens, 1, line));
            defined = true;
        }
        else {
            material = withProperty(material, tokens, line);
            defined = defined || !tokens.get(0).startsWith("#");
        }
    }
    if ( defined ) {
        library.put(material);
    }
    input.close();
    return library;
}

void _ReaderObjMaterialLibrary::put(const SimpleMaterial& material)
{
    long int at = names.indexOf(material.getName());
    if ( at >= 0 ) {
        materials.set(at, material);
        return;
    }
    names.add(material.getName());
    materials.add(material);
}

bool _ReaderObjMaterialLibrary::isEmpty() const
{
    return materials.size() == 0;
}

const SimpleMaterial* _ReaderObjMaterialLibrary::get(const java::String& name) const
{
    long int at = names.indexOf(name);
    return at < 0 ? 0 : &materials.get(at);
}

const SimpleMaterial& _ReaderObjMaterialLibrary::first() const
{
    return materials.get(0);
}
