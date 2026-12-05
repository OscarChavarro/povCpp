#ifndef __XML_TEST_DOCUMENTS__
#define __XML_TEST_DOCUMENTS__

#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "javax/xml/parsers/DocumentBuilder.h"
#include "javax/xml/transform/Transformer.h"
#include "org/w3c/dom/Document.h"
#include "org/w3c/dom/Element.h"

/**
The documents of a test, deleted with it, as the ones of the scene editor:
the XML persistence tests write elements and parse texts in them.
*/
class XmlTestDocuments {
  private:
    std::vector<org::w3c::dom::Document*> documents;

  public:
    ~XmlTestDocuments()
    {
        for ( org::w3c::dom::Document* document : documents ) {
            delete document;
        }
    }

    org::w3c::dom::Document* newDocument()
    {
        documents.push_back(javax::xml::parsers::DocumentBuilder::newDocument());
        return documents.back();
    }

    /** The root element of the text, or null if it is not well formed. */
    org::w3c::dom::Element* parse(const std::string& text)
    {
        org::w3c::dom::Document* document =
            javax::xml::parsers::DocumentBuilder::parseText(text.c_str());
        if ( document == nullptr ) {
            ADD_FAILURE() << "Not well formed: " << text;
            return nullptr;
        }
        documents.push_back(document);
        return document->getDocumentElement();
    }

    /**
    The element, of the document, written as an indented XML file, as the
    scene editor does, and parsed back.
    */
    org::w3c::dom::Element* throughIndentedText(
        org::w3c::dom::Element* element, org::w3c::dom::Document* document)
    {
        document->appendChild(element);
        javax::xml::transform::Transformer transformer;
        transformer.setOutputProperty(
            javax::xml::transform::Transformer::INDENT, "yes");
        std::string text = transformer.toXmlText(document).c_str();
        EXPECT_NE(text.find('\n'), std::string::npos);
        return parse(text);
    }
};

#endif
