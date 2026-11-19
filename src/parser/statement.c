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

static Node *parseVariableDeclaration(Parser *parser, bool isMutable) {
    assert(parser != NULL);

    if (advance(parser)) {
        return NULL;
    }

    if (parser->current.type != TT_Identifier || !parser->current.value) {
        reportAndRecover(parser, "Expected a variable name.");
        return NULL;
    }

    String *name = copyTokenValue(parser, &parser->current);
    if (!name) {
        return NULL;
    }

    if (advance(parser)) {
        string_free(name);
        return NULL;
    }

    bool hasType = false;
    DataType type = Type_Unit;
    if (parser->current.type == TT_Colon) {
        if (advance(parser)) {
            string_free(name);
            return NULL;
        }

        if (!parseType(parser, &type)) {
            string_free(name);
            return NULL;
        }
        hasType = true;
    }

    if (parser->current.type != TT_Assign) {
        reportAndRecover(parser, "Expected '=' in the variable declaration.");
        string_free(name);
        return NULL;
    }

    if (advance(parser)) {
        string_free(name);
        return NULL;
    }

    Node *initializer = parseExpression(parser);
    if (!initializer) {
        string_free(name);
        return NULL;
    }

    Node *node = newNode(parser, VariableDeclaration);
    if (!node) {
        string_free(name);
        node_free(initializer);
        return NULL;
    }

    node->variable.name = name;
    node->variable.isMutable = isMutable;
    node->variable.hasType = hasType;
    node->variable.type = type;
    node->variable.initializer = initializer;
    return node;
}

static Node *parseAssignment(Parser *parser) {
    assert(parser != NULL);

    String *name = copyTokenValue(parser, &parser->current);
    if (!name) {
        return NULL;
    }

    if (advance(parser)) {
        string_free(name);
        return NULL;
    }

    if (parser->current.type != TT_Assign) {
        reportAndRecover(parser, "Expected '=' in the assignment.");
        string_free(name);
        return NULL;
    }

    if (advance(parser)) {
        string_free(name);
        return NULL;
    }

    Node *value = parseExpression(parser);
    if (!value) {
        string_free(name);
        return NULL;
    }

    Node *node = newNode(parser, Assignment);
    if (!node) {
        string_free(name);
        node_free(value);
        return NULL;
    }

    node->assignment.name = name;
    node->assignment.value = value;
    return node;
}

static Node *parseExpressionStatement(Parser *parser) {
    assert(parser != NULL);

    Node *expression = parseExpression(parser);
    if (!expression) {
        return NULL;
    }

    Node *node = newNode(parser, ExpressionStatement);
    if (!node) {
        node_free(expression);
        return NULL;
    }

    node->expressionStatement.expression = expression;
    return node;
}

Node *parseStatement(Parser *parser) {
    assert(parser != NULL);

    Node *node = NULL;
    if (parser->current.type == TT_K_val || parser->current.type == TT_K_var) {
        node = parseVariableDeclaration(parser, parser->current.type == TT_K_var);
    } else if (parser->current.type == TT_Identifier && parser->next.type == TT_Assign) {
        node = parseAssignment(parser);
    } else {
        node = parseExpressionStatement(parser);
    }

    if (!node) {
        return NULL;
    }

    bool hadSemicolon = false;
    while (parser->current.type == TT_Semicolon) {
        hadSemicolon = true;
        if (advance(parser)) {
            node_free(node);
            return NULL;
        }
    }

    if (!hadSemicolon &&
        parser->current.type != TT_Newline &&
        parser->current.type != TT_EndOfFile &&
        parser->current.type != TT_UnIndent
    ) {
        reportAndRecover(parser, "Expected end of statement.");
        node_free(node);
        return NULL;
    }

    return node;
}
