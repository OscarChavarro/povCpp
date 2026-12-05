// Port of java/base/src/test/vsdk/toolkit/io/geometry/stepCad/reader/_StepTokenizerTest.java
#include <cstring>
#include <string>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "java/io/ByteArrayInputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/io/geometry/stepCad/reader/_StepEntity.h"
#include "vsdk/toolkit/io/geometry/stepCad/reader/_StepTokenizer.h"

namespace {

void parse(const char* text, _StepEntityMap& entities)
{
    java::ByteArrayInputStream in(
        reinterpret_cast<const unsigned char*>(text), (int)std::strlen(text));
    _StepTokenizer::parse(&in, entities);
}

/** The message of the IllegalArgumentException that the action throws. */
template <typename Action>
std::string illegalArgumentMessage(Action action)
{
    try {
        action();
    }
    catch ( const java::IllegalArgumentException& e ) {
        return e.getMessage().c_str();
    }
    ADD_FAILURE() << "No IllegalArgumentException was thrown";
    return "";
}

std::string joined(const java::ArrayList<java::String>& items)
{
    std::string out;
    long int i;
    for ( i = 0; i < items.size(); i++ ) {
        out += (i > 0 ? "|" : "") + std::string(items.get(i).c_str());
    }
    return out;
}

}

TEST(_StepTokenizerTest, given_dataSection_when_parsing_then_splitsAtTopLevelOnly)
{
    // 1. Arrange
    const char* text = "HEADER;\nFILE_NAME('x;y');\nENDSEC;\nDATA;\n"
        "#1=NAME('a;b,(c''d)',(#2,(#3)),.T.);\n"
        "#2=( A() B('))') );\n"
        "garbage;\n#x=FOO(1);\n#4=BAR;\n#5 FOO(1);\n"
        "#7 = lower ( 1.5E0 , $ ) ;\n"
        "#6=FOO(1;\n#8=FOO(1);\n"
        "ENDSEC;\nEND-ISO-10303-21;\n";
    _StepEntityMap entities;

    // Action
    parse(text, entities);

    // Assert
    EXPECT_EQ(3, entities.size());
    ASSERT_NE(nullptr, entities.get(1));
    ASSERT_NE(nullptr, entities.get(2));
    ASSERT_NE(nullptr, entities.get(7));
    EXPECT_STREQ("NAME", entities.get(1)->name.c_str());
    EXPECT_EQ("'a;b,(c''d)'|(#2,(#3))|.T.", joined(entities.get(1)->params));
    EXPECT_STREQ(_StepEntity::COMPLEX_NAME, entities.get(2)->name.c_str());
    EXPECT_EQ("( A() B('))') )", joined(entities.get(2)->params));
    EXPECT_STREQ("#7=LOWER[1.5E0, $]", entities.get(7)->toString().c_str());
}

TEST(_StepTokenizerTest, given_textsWithoutSections_when_parsing_then_throws)
{
    // Action
    std::string noData = illegalArgumentMessage([] {
        _StepEntityMap entities;
        parse("HEADER;\nENDSEC;\n", entities);
    });
    std::string noEnd = illegalArgumentMessage([] {
        _StepEntityMap entities;
        parse("DATA;\n#1=A(1);\n", entities);
    });

    // Assert
    EXPECT_NE(std::string::npos, noData.find("'DATA;'"));
    EXPECT_NE(std::string::npos, noEnd.find("'ENDSEC;'"));
}

TEST(_StepTokenizerTest, given_parameterTokens_when_decoding_then_givesTheirValues)
{
    // Action / Assert
    EXPECT_EQ(12, _StepTokenizer::parseRef(" #12 "));
    EXPECT_DOUBLE_EQ(-150.0, _StepTokenizer::parseDouble(" -1.5E2 "));
    EXPECT_EQ("1|(2,3)|'x,y'",
              joined(_StepTokenizer::parseAggregate(" (1, (2,3) ,'x,y') ")));
    EXPECT_EQ(0, _StepTokenizer::parseAggregate("()").size());
    EXPECT_EQ("a", joined(_StepTokenizer::splitTopLevelParams("a,")));
    EXPECT_EQ("|a", joined(_StepTokenizer::splitTopLevelParams(",a")));
    EXPECT_EQ(2, _StepTokenizer::splitTopLevelParams(",a").size());
    EXPECT_NE(std::string::npos, illegalArgumentMessage([] {
        _StepTokenizer::parseRef("12");
    }).find("reference"));
    illegalArgumentMessage([] { _StepTokenizer::parseRef(" "); });
    EXPECT_NE(std::string::npos, illegalArgumentMessage([] {
        _StepTokenizer::parseAggregate("#1");
    }).find("aggregate"));
    EXPECT_NE(std::string::npos, illegalArgumentMessage([] {
        _StepTokenizer::parseAggregate("(1,(2)");
    }).find("Unterminated"));
}
