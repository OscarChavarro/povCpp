#include <cmath>

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/symbolicAlgebra/AlgebraicExpression.h"
#include "vsdk/toolkit/common/symbolicAlgebra/AlgebraicExpressionException.h"
#include "vsdk/toolkit/common/symbolicAlgebra/_AlgebraicExpressionBinaryOperatorNode.h"
#include "vsdk/toolkit/common/symbolicAlgebra/_AlgebraicExpressionConstantNode.h"
#include "vsdk/toolkit/common/symbolicAlgebra/_AlgebraicExpressionUnaryOperatorNode.h"
#include "vsdk/toolkit/common/symbolicAlgebra/_AlgebraicExpressionVariableNode.h"

namespace {

java::String charToString(char c)
{
    char buffer[2] = {c, '\0'};
    return java::String(buffer);
}

//= Character classes of java.io.StreamTokenizer, as configured by the Java
//= version of setExpression: whitespaceChars(0, ' '), wordChars for letters,
//= digits, '_' and '.', ordinaryChar for the operators and parenthesis.
bool isWhitespaceClass(char c)
{
    return c > 0 && c <= ' ';
}

bool isDigitClass(char c)
{
    return c >= '0' && c <= '9';
}

bool isAlphaClass(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
        isDigitClass(c) || c == '_' || c == '.';
}

bool isNumber(const java::String& token)
{
    return isDigitClass(token.charAt(0)) || token.charAt(0) == '.';
}

/**
@return the value of a number: digits with an optional point, and an optional
exponent without sign
@throws AlgebraicExpressionException when it is not a number
*/
double parseNumber(const java::String& token)
{
    int n = token.length();
    int i = 0;
    int digits = 0;
    while ( i < n && isDigitClass(token.charAt(i)) ) {
        i++;
        digits++;
    }
    if ( i < n && token.charAt(i) == '.' ) {
        i++;
        while ( i < n && isDigitClass(token.charAt(i)) ) {
            i++;
            digits++;
        }
    }
    bool valid = digits > 0;
    if ( i < n && (token.charAt(i) == 'e' || token.charAt(i) == 'E') ) {
        i++;
        valid = valid && i < n;
        while ( i < n && isDigitClass(token.charAt(i)) ) {
            i++;
        }
    }
    if ( !valid || i < n ) {
        throw AlgebraicExpressionException(
            java::String("Parse error, invalid number \"") + token + "\"");
    }
    return java::Double::parseDouble(token);
}

void checkParenthesis(const java::ArrayList<java::String>& tokens)
{
    int level = 0;

    for ( int i = 0; i < tokens.size() && level >= 0; i++ ) {
        char c = tokens.get(i).charAt(0);
        if ( c == '(' ) {
            level++;
        }
        else if ( c == ')' ) {
            level--;
        }
    }
    if ( level != 0 ) {
        throw AlgebraicExpressionException(
            "Parse error, unbalanced parenthesis");
    }
}

void deleteNode(_AlgebraicExpressionNode* node)
{
    delete node;
}

}

AlgebraicExpression::AlgebraicExpression() : root(nullptr)
{
    defineValue("PI", M_PI);
    defineValue("E", M_E);
}

AlgebraicExpression::~AlgebraicExpression()
{
    deleteNode(root);
}

void AlgebraicExpression::defineValue(const java::String& name, double val)
{
    values.put(name, val);
}

java::String AlgebraicExpression::toString() const
{
    java::String msg;

    if ( root == nullptr ) {
        msg = "<Invalid Expression>";
    }
    else {
        msg = root->toString();
    }

    return msg;
}

double AlgebraicExpression::getVariableValue(const java::String& name) const
{
    const double* val = values.get(name);
    if ( val == nullptr ) {
        throw AlgebraicExpressionException(
            java::String("AlgebraicExpression.getVariableValue: Variable \"") +
            name + "\" not defined");
    }
    return *val;
}

bool AlgebraicExpression::isOperator(const java::String& cad)
{
    if ( cad.length() != 1 ) return false;
    switch ( cad.charAt(0) ) {
      case '+':
      case '-':
      case '*':
      case '/':
      case '^':
        return true;
      default:
        return false;
    }
}

java::ArrayList<java::String> AlgebraicExpression::tokenize(
    const java::String& text)
{
    // Emulation of java.io.StreamTokenizer.nextToken for the syntax set by
    // the Java version (see character classes above)
    java::ArrayList<java::String> tokens;
    int n = text.length();
    int position = 0;

    while ( true ) {
        while ( position < n && isWhitespaceClass(text.charAt(position)) ) {
            position++;
        }
        if ( position >= n ) {
            break;
        }
        char c = text.charAt(position);

        if ( isAlphaClass(c) ) {
            int start = position;
            while ( position < n && isAlphaClass(text.charAt(position)) ) {
                position++;
            }
            tokens.add(text.substring(start, position));
        }
        else {
            // Ordinary character (quote characters are skipped, as the
            // Java version does)
            if ( c != '\"' ) {
                tokens.add(charToString(c));
            }
            position++;
        }
    }
    return tokens;
}

_AlgebraicExpressionNode* AlgebraicExpression::buildExpressionTree(
    java::ArrayList<java::String>& tokens) const
{
    //-----------------------------------------------------------------
    int i;
    int level;
    char c;

    if ( tokens.size() == 0 ) {
        throw AlgebraicExpressionException("Parse error, missing operand");
    }

    //- Trim out embracing parenthesis from expression ----------------
    while ( tokens.get(0).equals("(") &&
            tokens.get(tokens.size()-1).equals(")") ) {
        level = 0;
        bool trim = true;

        for ( i = 0; i < tokens.size(); i++ ) {
            c = tokens.get(i).charAt(0);
            if ( c == '(' ) {
                level++;
            }
            else if ( c == ')' ) {
                level--;
            }
            if ( level == 0 && i < (tokens.size()-1) ) {
                trim = false;
            }
        }

        if ( !trim ) {
            break;
        }
        tokens.remove((long)(tokens.size()-1));
        tokens.remove((long)0);
        if ( tokens.size() == 0 ) {
            throw AlgebraicExpressionException("Parse error, empty parenthesis");
        }
    }

    //- Trivial case: if I am a single token, I create myself here ----
    if ( tokens.size() == 1 ) {
        java::String token = tokens.get(0);
        if ( isOperator(token) ) {
            throw AlgebraicExpressionException(
                java::String("Parse error, invalid placement for operator \'") +
                token + "\'");
        }
        else if ( isNumber(token) ) {
            return new _AlgebraicExpressionConstantNode(parseNumber(token));
        }
        else {
            return new _AlgebraicExpressionVariableNode(this, token);
        }
    }

    //- Recursive cases -----------------------------------------------
    // Search for the top level binary operator that is evaluated last
    int lastAdditive = -1;
    int lastMultiplicative = -1;
    int firstPower = -1;
    bool operandExpected = true;

    level = 0;
    for ( i = 0; i < tokens.size(); i++ ) {
        c = tokens.get(i).charAt(0);
        if ( c == '(' ) {
            level++;
            continue;
        }
        else if ( c == ')' ) {
            level--;
            operandExpected = false;
            continue;
        }
        if ( level != 0 ) {
            continue;
        }
        if ( !isOperator(tokens.get(i)) ) {
            operandExpected = false;
        }
        else if ( operandExpected ) {
            // Only the sign of an operand can be here
            if ( c != '-' ) {
                throw AlgebraicExpressionException(
                    java::String("Parse error, invalid placement for operator \'") +
                    tokens.get(i) + "\'");
            }
        }
        else {
            operandExpected = true;
            if ( c == '+' || c == '-' ) {
                // Left associative: the last one is the main one
                lastAdditive = i;
            }
            else if ( c == '*' || c == '/' ) {
                lastMultiplicative = i;
            }
            else if ( firstPower < 0 ) {
                // Right associative: the first one is the main one
                firstPower = i;
            }
        }
    }

    // The sign of an operand goes before `^`, and after the others
    int mainConnector = lastAdditive;
    if ( mainConnector < 0 ) {
        mainConnector = lastMultiplicative;
    }
    if ( mainConnector < 0 && tokens.get(0).charAt(0) == '-' ) {
        tokens.remove((long)0);
        if ( tokens.size() == 1 && isNumber(tokens.get(0)) ) {
            return new _AlgebraicExpressionConstantNode(
                -parseNumber(tokens.get(0)));
        }
        _AlgebraicExpressionUnaryOperatorNode* uo;
        uo = new _AlgebraicExpressionUnaryOperatorNode(this, "-");
        try {
            uo->setOperand(buildExpressionTree(tokens));
        }
        catch ( ... ) {
            delete uo;
            throw;
        }
        return uo;
    }
    if ( mainConnector < 0 ) {
        mainConnector = firstPower;
    }

    if ( mainConnector < 0 ) {
        // Try a funcional form expression
        java::String functionName = tokens.get(0);
        if ( functionName.equals("(") || isNumber(functionName) ) {
            throw AlgebraicExpressionException(
                java::String("Parse error, missing operator after \"") +
                functionName + "\"");
        }
        _AlgebraicExpressionUnaryOperatorNode* uo;
        uo = new _AlgebraicExpressionUnaryOperatorNode(this, functionName);
        tokens.remove((long)0);
        try {
            uo->setOperand(buildExpressionTree(tokens));
        }
        catch ( ... ) {
            delete uo;
            throw;
        }
        return uo;
    }

    char op = tokens.get(mainConnector).charAt(0);

    java::ArrayList<java::String> leftTokens;
    for ( i = 0; i < mainConnector && i < tokens.size(); i++ ) {
        leftTokens.add(tokens.get(i));
    }

    java::ArrayList<java::String> rightTokens;
    for ( i = mainConnector + 1; i < tokens.size(); i++ ) {
        rightTokens.add(tokens.get(i));
    }

    _AlgebraicExpressionBinaryOperatorNode* bo;
    bo = new _AlgebraicExpressionBinaryOperatorNode(this, op);
    try {
        bo->setLeftOperand(buildExpressionTree(leftTokens));
        bo->setRightOperand(buildExpressionTree(rightTokens));
    }
    catch ( ... ) {
        delete bo;
        throw;
    }
    return bo;
}

void AlgebraicExpression::setExpression(const java::String& regexp)
{
    java::ArrayList<java::String> tokens = tokenize(regexp);
    checkParenthesis(tokens);

    //-----------------------------------------------------------------
    _AlgebraicExpressionNode* newRoot = buildExpressionTree(tokens);
    deleteNode(root);
    root = newRoot;
}

double AlgebraicExpression::eval() const
{
    if ( root == nullptr ) {
        throw AlgebraicExpressionException(
            "Null expression, can not evaluate.");
    }
    return root->eval();
}

//= Nodes ===================================================================

_AlgebraicExpressionConstantNode::_AlgebraicExpressionConstantNode(double val)
    : val(val)
{
}

double _AlgebraicExpressionConstantNode::eval() const
{
    return val;
}

java::String _AlgebraicExpressionConstantNode::toString() const
{
    return VSDK::formatDouble(val);
}

_AlgebraicExpressionVariableNode::_AlgebraicExpressionVariableNode(
    const AlgebraicExpression* parent, const java::String& name)
    : parent(parent), name(name)
{
}

double _AlgebraicExpressionVariableNode::eval() const
{
    return parent->getVariableValue(name);
}

java::String _AlgebraicExpressionVariableNode::toString() const
{
    return name;
}

_AlgebraicExpressionUnaryOperatorNode::_AlgebraicExpressionUnaryOperatorNode(
    const AlgebraicExpression* parent, const java::String& operatorName)
    : parent(parent), operatorName(operatorName), operand(nullptr)
{
}

_AlgebraicExpressionUnaryOperatorNode::~_AlgebraicExpressionUnaryOperatorNode()
{
    delete operand;
}

void _AlgebraicExpressionUnaryOperatorNode::setOperand(
    _AlgebraicExpressionNode* operand)
{
    if ( this->operand != operand ) {
        delete this->operand;
    }
    this->operand = operand;
}

double _AlgebraicExpressionUnaryOperatorNode::eval() const
{
    double operandValue = operand->eval();
    double val = NAN;

    if ( operatorName.equals("sin") ) {
        val = std::sin(operandValue);
    }
    else if ( operatorName.equals("cos") ) {
        val = std::cos(operandValue);
    }
    else if ( operatorName.equals("tan") ) {
        val = std::tan(operandValue);
    }
    else if ( operatorName.equals("asin") ) {
        val = std::asin(operandValue);
    }
    else if ( operatorName.equals("acos") ) {
        val = std::acos(operandValue);
    }
    else if ( operatorName.equals("atan") ) {
        val = std::atan(operandValue);
    }
    else if ( operatorName.equals("abs") ) {
        val = std::fabs(operandValue);
    }
    else if ( operatorName.equals("cbrt") ) {
        val = std::cbrt(operandValue);
    }
    else if ( operatorName.equals("ceil") ) {
        val = std::ceil(operandValue);
    }
    else if ( operatorName.equals("sinh") ) {
        val = std::sinh(operandValue);
    }
    else if ( operatorName.equals("cosh") ) {
        val = std::cosh(operandValue);
    }
    else if ( operatorName.equals("tanh") ) {
        val = std::tanh(operandValue);
    }
    else if ( operatorName.equals("toDegrees") ) {
        // Same constant factors as java.lang.Math
        val = operandValue * (180.0 / M_PI);
    }
    else if ( operatorName.equals("toRadians") ) {
        val = operandValue * (M_PI / 180.0);
    }
    else if ( operatorName.equals("exp") ) {
        val = std::exp(operandValue);
    }
    else if ( operatorName.equals("floor") ) {
        val = std::floor(operandValue);
    }
    else if ( operatorName.equals("log") ) {
        val = std::log(operandValue);
    }
    else if ( operatorName.equals("ln") ) {
        val = std::log(operandValue);
    }
    else if ( operatorName.equals("log10") ) {
        val = std::log10(operandValue);
    }
    else if ( operatorName.equals("sqrt") ) {
        val = std::sqrt(operandValue);
    }
    else if ( operatorName.equals("-") ) {
        val = -operandValue;
    }
    else {
        throw AlgebraicExpressionException(
            java::String("Unknown unary operator or function \"") +
            operatorName + "\"");
    }
    return val;
}

java::String _AlgebraicExpressionUnaryOperatorNode::toString() const
{
    java::String msg;

    msg = operatorName + "(";
    msg += operand->toString();
    msg += ")";
    return msg;
}

_AlgebraicExpressionBinaryOperatorNode::_AlgebraicExpressionBinaryOperatorNode(
    const AlgebraicExpression* parent, char op)
    : parent(parent), operatorChar(op), leftOperand(nullptr),
      rightOperand(nullptr)
{
}

_AlgebraicExpressionBinaryOperatorNode::~_AlgebraicExpressionBinaryOperatorNode()
{
    delete leftOperand;
    delete rightOperand;
}

void _AlgebraicExpressionBinaryOperatorNode::setLeftOperand(
    _AlgebraicExpressionNode* operand)
{
    if ( leftOperand != operand ) {
        delete leftOperand;
    }
    leftOperand = operand;
}

void _AlgebraicExpressionBinaryOperatorNode::setRightOperand(
    _AlgebraicExpressionNode* operand)
{
    if ( rightOperand != operand ) {
        delete rightOperand;
    }
    rightOperand = operand;
}

double _AlgebraicExpressionBinaryOperatorNode::eval() const
{
    double lval = leftOperand->eval();
    double rval = rightOperand->eval();
    double val;

    switch ( operatorChar ) {
      case '+':    val = lval + rval;    break;
      case '-':    val = lval - rval;    break;
      case '*':    val = lval * rval;    break;
      case '/':    val = lval / rval;    break;
      case '^':    val = std::pow(lval, rval);    break;
      default:
        throw AlgebraicExpressionException(
            java::String("Unknown binary operator \"") +
            charToString(operatorChar) + "\"");
    }
    return val;
}

java::String _AlgebraicExpressionBinaryOperatorNode::toString() const
{
    return java::String("(") + leftOperand->toString() + ") " +
        charToString(operatorChar) + " (" + rightOperand->toString() + ")";
}
