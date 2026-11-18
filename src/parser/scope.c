#include "parser_internal.h"

#include <assert.h>
#include <stdlib.h>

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
                } else if (parser->current.type == TT_UnIndent) {
                    if (depth <= 1) {
                        if (advance(parser)) {
                            node_free(scope);
                            return NULL;
                        }
                        return scope;
                    }
                    depth--;
                }

                if (advance(parser)) {
                    node_free(scope);
                    return NULL;
                }
            }
        }

        return scope;
    }

    while (parser->current.type != TT_Newline && parser->current.type != TT_EndOfFile) {
        if (advance(parser)) {
            node_free(scope);
            return NULL;
        }
    }

    return scope;
}
