/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  scope.c - syntaktická analýza bloků
 * Autor:   Daniel Nos (xnosda00)
 */

#include "parser_internal.h"

#include <assert.h>

static bool isUnsupportedStatement(TokenType type) {
    switch (type) {
        case TT_K_for:
        case TT_K_def:
        case TT_K_match:
        case TT_K_case:
        case TT_K_class:
        case TT_K_extension:
        case TT_K_type:
            return true;
        default:
            return false;
    }
}

static bool skipUnsupported(Parser *parser) {
    assert(parser != NULL);

    if (recoverToNewline(parser)) {
        return true;
    }

    if (advance(parser)) {
        return true;
    }

    if (parser->current.type != TT_Indent) {
        return false;
    }

    size_t depth = 0;
    while (parser->current.type != TT_EndOfFile) {
        if (parser->current.type == TT_Indent) {
            depth++;
        } else if (parser->current.type == TT_UnIndent) {
            if (depth <= 1) {
                if (advance(parser)) {
                    return true;
                }
                return false;
            }
            depth--;
        }

        if (advance(parser)) {
            return true;
        }
    }

    return false;
}

static bool parseScopeItem(Parser *parser, Node *scope) {
    assert(parser != NULL);
    assert(scope != NULL);

    if (isUnsupportedStatement(parser->current.type)) {
        if (reportSyntaxError(parser, "Unsupported statement in the base language.")) {
            return false;
        }
        return !skipUnsupported(parser);
    }

    Node *statement = parseStatement(parser);
    if (!statement) {
        return !parserShouldStop(parser);
    }

    if (!array_append(scope->scope.statements, statement)) {
        node_free(statement);
        reportInternalError(parser, "Out of memory.");
        return false;
    }

    return true;
}

static Node *finishScope(Parser *parser, Node *scope, bool sawItem) {
    assert(parser != NULL);
    assert(scope != NULL);

    if (!sawItem || array_length(scope->scope.statements) == 0) {
        reportSyntaxError(parser, "Expected an indented block.");
        node_free(scope);
        return NULL;
    }

    return scope;
}

Node *parseScope(Parser *parser) {
    assert(parser != NULL);

    Node *scope = node_new(parser, Scope);
    if (!scope) {
        return NULL;
    }

    scope->scope.statements = array_new(8);
    if (!scope->scope.statements) {
        reportInternalError(parser, "Out of memory.");
        node_free(scope);
        return NULL;
    }

    bool sawItem = false;

    if (parser->current.type == TT_Newline) {
        if (advance(parser)) {
            node_free(scope);
            return NULL;
        }

        if (parser->current.type == TT_Indent) {
            size_t depth = 0;

            while (parser->current.type != TT_EndOfFile) {
                if (parser->current.type == TT_Indent) {
                    depth++;
                    if (advance(parser)) {
                        node_free(scope);
                        return NULL;
                    }
                    continue;
                }

                if (parser->current.type == TT_UnIndent) {
                    if (depth <= 1) {
                        if (advance(parser)) {
                            node_free(scope);
                            return NULL;
                        }
                        return finishScope(parser, scope, sawItem);
                    }
                    depth--;
                    if (advance(parser)) {
                        node_free(scope);
                        return NULL;
                    }
                    continue;
                }

                if (parser->current.type == TT_Newline) {
                    if (advance(parser)) {
                        node_free(scope);
                        return NULL;
                    }
                    continue;
                }

                sawItem = true;
                if (!parseScopeItem(parser, scope)) {
                    node_free(scope);
                    return NULL;
                }
            }
        }

        return finishScope(parser, scope, sawItem);
    }

    while (parser->current.type != TT_Newline &&
           parser->current.type != TT_EndOfFile &&
           parser->current.type != TT_UnIndent) {
        sawItem = true;
        if (!parseScopeItem(parser, scope)) {
            node_free(scope);
            return NULL;
        }
    }

    return finishScope(parser, scope, sawItem);
}

Node *parseExpressionBody(Parser *parser) {
    assert(parser != NULL);

    Node *scope = node_new(parser, Scope);
    if (!scope) {
        return NULL;
    }

    scope->scope.statements = array_new(1);
    if (!scope->scope.statements) {
        reportInternalError(parser, "Out of memory.");
        node_free(scope);
        return NULL;
    }

    Node *expression = parseExpression(parser);
    if (!expression) {
        node_free(scope);
        return NULL;
    }

    Node *statement = node_new(parser, ExpressionStatement);
    if (!statement) {
        node_free(expression);
        node_free(scope);
        return NULL;
    }

    statement->expressionStatement.expression = expression;

    if (!array_append(scope->scope.statements, statement)) {
        node_free(statement);
        reportInternalError(parser, "Out of memory.");
        node_free(scope);
        return NULL;
    }

    if (parser->current.type != TT_Newline &&
        parser->current.type != TT_EndOfFile &&
        parser->current.type != TT_UnIndent
    ) {
        reportSyntaxError(parser, "Expected a single expression in the function body.");
        node_free(scope);
        return NULL;
    }

    return scope;
}
