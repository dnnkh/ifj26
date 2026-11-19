#include "parser_internal.h"

#include <assert.h>
#include <stdlib.h>

static bool isUnsupportedStatement(TokenType type) {
    switch (type) {
        case TT_K_if:
        case TT_K_while:
        case TT_K_return:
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

Node *parseScope(Parser *parser) {
    assert(parser != NULL);

    Node *scope = malloc(sizeof(Node));
    if (!scope) {
        reportInternalError(parser, "Out of memory.");
        return NULL;
    }

    scope->type = Scope;
    scope->scope.statements = array_new(8);
    if (!scope->scope.statements) {
        reportInternalError(parser, "Out of memory.");
        free(scope);
        return NULL;
    }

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
                        return scope;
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

                if (!parseScopeItem(parser, scope)) {
                    node_free(scope);
                    return NULL;
                }
            }
        }

        return scope;
    }

    while (parser->current.type != TT_Newline &&
           parser->current.type != TT_EndOfFile &&
           parser->current.type != TT_UnIndent) {
        if (!parseScopeItem(parser, scope)) {
            node_free(scope);
            return NULL;
        }
    }

    return scope;
}
