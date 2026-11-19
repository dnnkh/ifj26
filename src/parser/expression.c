#include "parser_internal.h"

#include <assert.h>
#include <stdlib.h>

static Node *newNode(Parser *parser, NodeType type) {
    assert(parser != NULL);

    Node *node = malloc(sizeof(Node));
    if (!node) {
        reportInternalError(parser, "Out of memory.");
        return NULL;
    }

    node->type = type;
    return node;
}

static void reportAndRecover(Parser *parser, char *message) {
    assert(parser != NULL);
    assert(message != NULL);

    if (reportSyntaxError(parser, message)) {
        return;
    }

    recoverToNewline(parser);
}

static Node *makeLiteral(Parser *parser, DataType type) {
    assert(parser != NULL);

    String *value = copyTokenValue(parser, &parser->current);
    if (!value) {
        return NULL;
    }

    if (advance(parser)) {
        string_free(value);
        return NULL;
    }

    Node *node = newNode(parser, Literal);
    if (!node) {
        string_free(value);
        return NULL;
    }

    node->literal.type = type;
    node->literal.value = value;
    return node;
}

static Node *parseFunctionCall(Parser *parser) {
    assert(parser != NULL);

    String *name = copyTokenValue(parser, &parser->current);
    if (!name) {
        return NULL;
    }

    if (advance(parser)) {
        string_free(name);
        return NULL;
    }

    if (parser->current.type == TT_L_Unit) {
        if (advance(parser)) {
            string_free(name);
            return NULL;
        }

        Array *arguments = array_new(4);
        if (!arguments) {
            reportInternalError(parser, "Out of memory.");
            string_free(name);
            return NULL;
        }

        Node *node = newNode(parser, FunctionCall);
        if (!node) {
            array_free(arguments, freeNodeItem);
            string_free(name);
            return NULL;
        }

        node->functionCall.name = name;
        node->functionCall.arguments = arguments;
        return node;
    }

    if (parser->current.type != TT_LeftParenthesis) {
        reportAndRecover(parser, "Expected '(' in the function call.");
        string_free(name);
        return NULL;
    }

    if (advance(parser)) {
        string_free(name);
        return NULL;
    }

    Array *arguments = array_new(4);
    if (!arguments) {
        reportInternalError(parser, "Out of memory.");
        string_free(name);
        return NULL;
    }

    if (parser->current.type != TT_RightParenthesis) {
        while (true) {
            Node *argument = parseExpression(parser);
            if (!argument) {
                array_free(arguments, freeNodeItem);
                string_free(name);
                return NULL;
            }

            if (!array_append(arguments, argument)) {
                node_free(argument);
                reportInternalError(parser, "Out of memory.");
                array_free(arguments, freeNodeItem);
                string_free(name);
                return NULL;
            }

            if (parser->current.type == TT_Comma) {
                if (advance(parser)) {
                    array_free(arguments, freeNodeItem);
                    string_free(name);
                    return NULL;
                }
                continue;
            }

            break;
        }
    }

    if (parser->current.type != TT_RightParenthesis) {
        reportAndRecover(parser, "Expected ')' in the function call.");
        array_free(arguments, freeNodeItem);
        string_free(name);
        return NULL;
    }

    if (advance(parser)) {
        array_free(arguments, freeNodeItem);
        string_free(name);
        return NULL;
    }

    Node *node = newNode(parser, FunctionCall);
    if (!node) {
        array_free(arguments, freeNodeItem);
        string_free(name);
        return NULL;
    }

    node->functionCall.name = name;
    node->functionCall.arguments = arguments;
    return node;
}

static Node *parsePrimary(Parser *parser) {
    assert(parser != NULL);

    switch (parser->current.type) {
        case TT_L_Int:
            return makeLiteral(parser, Type_Int);

        case TT_L_Double:
            return makeLiteral(parser, Type_Double);

        case TT_L_String:
            return makeLiteral(parser, Type_String);

        case TT_L_Unit: {
            Node *node = newNode(parser, Literal);
            if (!node) {
                return NULL;
            }

            node->literal.type = Type_Unit;
            node->literal.value = NULL;

            if (advance(parser)) {
                node_free(node);
                return NULL;
            }

            return node;
        }

        case TT_Identifier: {
            if (parser->next.type == TT_LeftParenthesis || parser->next.type == TT_L_Unit) {
                return parseFunctionCall(parser);
            }

            String *name = copyTokenValue(parser, &parser->current);
            if (!name) {
                return NULL;
            }

            if (advance(parser)) {
                string_free(name);
                return NULL;
            }

            Node *node = newNode(parser, VariableReference);
            if (!node) {
                string_free(name);
                return NULL;
            }

            node->variableReference.name = name;
            return node;
        }

        case TT_LeftParenthesis: {
            if (advance(parser)) {
                return NULL;
            }

            Node *inner = parseExpression(parser);
            if (!inner) {
                return NULL;
            }

            if (parser->current.type != TT_RightParenthesis) {
                reportSyntaxError(parser, "Expected ')' after the expression.");
                recoverToNewline(parser);
                node_free(inner);
                return NULL;
            }

            if (advance(parser)) {
                node_free(inner);
                return NULL;
            }

            return inner;
        }
        
        default:
            reportSyntaxError(parser, "Expected an expression.");
            recoverToNewline(parser);
            return NULL;
    }
}

static Node *parseUnary(Parser *parser) {
    assert(parser != NULL);

    TokenType type = parser->current.type;
    if (type != TT_OP_Plus && type != TT_OP_Minus && type != TT_ExclamationMark) {
        return parsePrimary(parser);
    }

    if (advance(parser)) {
        return NULL;
    }

    Node *operand = parseUnary(parser);
    if (!operand) {
        return NULL;
    }

    Node *node = newNode(parser, UnaryOperation);
    if (!node) {
        node_free(operand);
        return NULL;
    }

    node->unary.operator = type;
    node->unary.operand = operand;
    return node;
}

static Node *makeBinary(Parser *parser, TokenType type, Node *left, Node *right) {
    assert(parser != NULL);
    assert(left != NULL);
    assert(right != NULL);

    Node *node = newNode(parser, BinaryOperation);
    if (!node) {
        node_free(left);
        node_free(right);
        return NULL;
    }

    node->binary.operator = type;
    node->binary.left = left;
    node->binary.right = right;
    return node;
}

static Node *parseMultiplicative(Parser *parser) {
    assert(parser != NULL);

    Node *left = parseUnary(parser);
    if (!left) {
        return NULL;
    }

    while (parser->current.type == TT_OP_Star || parser->current.type == TT_OP_Backslash) {
        TokenType type = parser->current.type;

        if (advance(parser)) {
            node_free(left);
            return NULL;
        }

        Node *right = parseUnary(parser);
        if (!right) {
            node_free(left);
            return NULL;
        }

        left = makeBinary(parser, type, left, right);
        if (!left) {
            return NULL;
        }
    }

    return left;
}

static Node *parseAdditive(Parser *parser) {
    assert(parser != NULL);

    Node *left = parseMultiplicative(parser);
    if (!left) {
        return NULL;
    }

    while (parser->current.type == TT_OP_Plus || parser->current.type == TT_OP_Minus) {
        TokenType type = parser->current.type;

        if (advance(parser)) {
            node_free(left);
            return NULL;
        }

        Node *right = parseMultiplicative(parser);
        if (!right) {
            node_free(left);
            return NULL;
        }

        left = makeBinary(parser, type, left, right);
        if (!left) {
            return NULL;
        }
    }

    return left;
}

static Node *parseRelational(Parser *parser) {
    assert(parser != NULL);

    Node *left = parseAdditive(parser);
    if (!left) {
        return NULL;
    }

    while (parser->current.type == TT_OP_Lower ||
           parser->current.type == TT_OP_LowerEqual ||
           parser->current.type == TT_OP_Greater ||
           parser->current.type == TT_OP_GreaterEqual
    ) {
        TokenType type = parser->current.type;

        if (advance(parser)) {
            node_free(left);
            return NULL;
        }

        Node *right = parseAdditive(parser);
        if (!right) {
            node_free(left);
            return NULL;
        }

        left = makeBinary(parser, type, left, right);
        if (!left) {
            return NULL;
        }
    }

    return left;
}

static Node *parseEquality(Parser *parser) {
    assert(parser != NULL);

    Node *left = parseRelational(parser);
    if (!left) {
        return NULL;
    }

    while (parser->current.type == TT_OP_Equal || parser->current.type == TT_OP_NotEqual) {
        TokenType type = parser->current.type;

        if (advance(parser)) {
            node_free(left);
            return NULL;
        }

        Node *right = parseRelational(parser);
        if (!right) {
            node_free(left);
            return NULL;
        }

        left = makeBinary(parser, type, left, right);
        if (!left) {
            return NULL;
        }
    }

    return left;
}

Node *parseExpression(Parser *parser) {
    assert(parser != NULL);

    return parseEquality(parser);
}
