/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  statement.c - syntaktická analýza příkazů
 * Autor:   Daniel Nos (xnosda00)
 */

#include "parser_internal.h"

#include <assert.h>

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

    Node *node = node_new(parser, VariableDeclaration);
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

    Node *node = node_new(parser, Assignment);
    if (!node) {
        string_free(name);
        node_free(value);
        return NULL;
    }

    node->assignment.name = name;
    node->assignment.value = value;
    return node;
}

static Node *parseReturn(Parser *parser) {
    assert(parser != NULL);

    if (advance(parser)) {
        return NULL;
    }

    Node *value = NULL;
    if (parser->current.type != TT_Newline &&
        parser->current.type != TT_EndOfFile &&
        parser->current.type != TT_UnIndent &&
        parser->current.type != TT_Semicolon
    ) {
        value = parseExpression(parser);
        if (!value) {
            return NULL;
        }
    }

    Node *node = node_new(parser, Return);
    if (!node) {
        if (value) {
            node_free(value);
        }
        return NULL;
    }

    node->returnStatement.value = value;
    return node;
}

static Node *parseIf(Parser *parser) {
    assert(parser != NULL);

    if (advance(parser)) {
        return NULL;
    }

    Node *condition = parseCondition(parser);
    if (!condition) {
        return NULL;
    }

    if (parser->current.type != TT_K_then) {
        reportAndRecover(parser, "Expected 'then' in the if statement.");
        node_free(condition);
        return NULL;
    }

    if (advance(parser)) {
        node_free(condition);
        return NULL;
    }

    if (parser->current.type != TT_Newline) {
        reportAndRecover(parser, "Expected an indented block after 'then'.");
        node_free(condition);
        return NULL;
    }

    Node *thenBody = parseScope(parser);
    if (!thenBody) {
        node_free(condition);
        return NULL;
    }

    if (parser->current.type != TT_K_else) {
        reportAndRecover(parser, "Expected 'else' in the if statement.");
        node_free(thenBody);
        node_free(condition);
        return NULL;
    }

    if (advance(parser)) {
        node_free(thenBody);
        node_free(condition);
        return NULL;
    }

    if (parser->current.type != TT_Newline) {
        reportAndRecover(parser, "Expected an indented block after 'else'.");
        node_free(thenBody);
        node_free(condition);
        return NULL;
    }

    Node *elseBody = parseScope(parser);
    if (!elseBody) {
        node_free(thenBody);
        node_free(condition);
        return NULL;
    }

    Node *node = node_new(parser, If);
    if (!node) {
        node_free(condition);
        node_free(thenBody);
        node_free(elseBody);
        return NULL;
    }

    node->ifStatement.condition = condition;
    node->ifStatement.thenBody = thenBody;
    node->ifStatement.elseBody = elseBody;
    node->ifStatement.isExpression = false;
    return node;
}

static Node *parseWhile(Parser *parser) {
    assert(parser != NULL);

    if (advance(parser)) {
        return NULL;
    }

    Node *condition = parseCondition(parser);
    if (!condition) {
        return NULL;
    }

    if (parser->current.type != TT_K_do) {
        reportAndRecover(parser, "Expected 'do' in the while statement.");
        node_free(condition);
        return NULL;
    }

    if (advance(parser)) {
        node_free(condition);
        return NULL;
    }

    if (parser->current.type != TT_Newline) {
        reportAndRecover(parser, "Expected an indented block after 'do'.");
        node_free(condition);
        return NULL;
    }

    Node *body = parseScope(parser);
    if (!body) {
        node_free(condition);
        return NULL;
    }

    Node *node = node_new(parser, While);
    if (!node) {
        node_free(condition);
        node_free(body);
        return NULL;
    }

    node->whileStatement.condition = condition;
    node->whileStatement.body = body;
    return node;
}

static Node *parseExpressionStatement(Parser *parser) {
    assert(parser != NULL);

    Node *expression = parseExpression(parser);
    if (!expression) {
        return NULL;
    }

    Node *node = node_new(parser, ExpressionStatement);
    if (!node) {
        node_free(expression);
        return NULL;
    }

    node->expressionStatement.expression = expression;
    return node;
}

static bool isLeadingOperator(TokenType type) {
    switch (type) {
        case TT_Assign:
        case TT_Colon:
        case TT_Comma:
        case TT_OP_Plus:
        case TT_OP_Minus:
        case TT_OP_Star:
        case TT_OP_Backslash:
        case TT_OP_Lower:
        case TT_OP_LowerEqual:
        case TT_OP_Greater:
        case TT_OP_GreaterEqual:
        case TT_OP_Equal:
        case TT_OP_NotEqual:
        case TT_ExclamationMark:
            return true;
        default:
            return false;
    }
}

Node *parseStatement(Parser *parser) {
    assert(parser != NULL);

    if (isLeadingOperator(parser->current.type)) {
        reportAndRecover(parser, "A statement cannot start with an operator.");
        return NULL;
    }

    Node *node = NULL;
    if (parser->current.type == TT_K_val || parser->current.type == TT_K_var) {
        node = parseVariableDeclaration(parser, parser->current.type == TT_K_var);
    } else if (parser->current.type == TT_Identifier && parser->next.type == TT_Assign) {
        node = parseAssignment(parser);
    } else if (parser->current.type == TT_K_return) {
        node = parseReturn(parser);
    } else if (parser->current.type == TT_K_if) {
        node = parseIf(parser);
    } else if (parser->current.type == TT_K_while) {
        node = parseWhile(parser);
    } else {
        node = parseExpressionStatement(parser);
    }

    if (!node) {
        return NULL;
    }

    bool isBlock = node->type == If || node->type == While;
    bool hadSemicolon = false;
    while (parser->current.type == TT_Semicolon) {
        hadSemicolon = true;
        if (advance(parser)) {
            node_free(node);
            return NULL;
        }
    }

    if (!isBlock &&
        !hadSemicolon &&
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
