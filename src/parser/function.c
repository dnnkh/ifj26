/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  function.c - syntaktická analýza definic funkcí
 * Autor:   Daniel Nos (xnosda00)
 */

#include "parser_internal.h"

#include <assert.h>
#include <stdlib.h>

bool parseType(Parser *parser, DataType *type) {
    assert(parser != NULL);
    assert(type != NULL);

    switch (parser->current.type) {
        case TT_K_Int:
            *type = Type_Int;
            break;
        case TT_K_Double:
            *type = Type_Double;
            break;
        case TT_K_String:
            *type = Type_String;
            break;
        case TT_K_Unit:
            *type = Type_Unit;
            break;
        default:
            reportSyntaxError(parser, "Expected a type.");
            recoverToNewline(parser);
            return false;
    }

    return !advance(parser);
}

static Array *parseParameters(Parser *parser) {
    assert(parser != NULL);

    Array *parameters = array_new(4);
    if (!parameters) {
        reportInternalError(parser, "Out of memory.");
        return NULL;
    }

    if (parser->current.type == TT_L_Unit) {
        if (advance(parser)) {
            array_free(parameters, NULL);
            return NULL;
        }

        return parameters;
    }

    if (parser->current.type != TT_LeftParenthesis) {
        reportSyntaxError(parser, "Expected a parameter list.");
        recoverToNewline(parser);
        array_free(parameters, NULL);
        return NULL;
    }

    if (advance(parser)) {
        array_free(parameters, NULL);
        return NULL;
    }

    while (parser->current.type != TT_RightParenthesis) {
        if (parser->current.type != TT_Identifier || !parser->current.value) {
            reportSyntaxError(parser, "Expected a parameter name.");
            recoverToNewline(parser);
            array_free(parameters, freeParameter);
            return NULL;
        }

        Parameter *parameter = malloc(sizeof(Parameter));
        if (!parameter) {
            reportInternalError(parser, "Out of memory.");
            array_free(parameters, freeParameter);
            return NULL;
        }

        parameter->name = string_copy(parser->current.value);
        if (!parameter->name) {
            free(parameter);
            reportInternalError(parser, "Out of memory.");
            array_free(parameters, freeParameter);
            return NULL;
        }

        if (advance(parser)) {
            freeParameter(parameter);
            array_free(parameters, freeParameter);
            return NULL;
        }

        if (parser->current.type != TT_Colon) {
            reportSyntaxError(parser, "Expected ':' after the parameter name.");
            recoverToNewline(parser);
            freeParameter(parameter);
            array_free(parameters, freeParameter);
            return NULL;
        }

        if (advance(parser)) {
            freeParameter(parameter);
            array_free(parameters, freeParameter);
            return NULL;
        }

        if (!parseType(parser, &parameter->type)) {
            freeParameter(parameter);
            array_free(parameters, freeParameter);
            return NULL;
        }

        if (!array_append(parameters, parameter)) {
            freeParameter(parameter);
            reportInternalError(parser, "Out of memory.");
            array_free(parameters, freeParameter);
            return NULL;
        }

        if (parser->current.type == TT_Comma) {
            size_t commaRow = parser->current.row;
            if (advance(parser)) {
                array_free(parameters, freeParameter);
                return NULL;
            }

            if (parser->current.type == TT_RightParenthesis) {
                if (parser->current.row <= commaRow) {
                    reportSyntaxError(parser, "A trailing comma must be followed by a newline before ')'.");
                    array_free(parameters, freeParameter);
                    return NULL;
                }
                break;
            }
            continue;
        }

        if (parser->current.type == TT_RightParenthesis) {
            break;
        }

        reportSyntaxError(parser, "Expected ',' or ')' in the parameter list.");
        recoverToNewline(parser);
        array_free(parameters, freeParameter);
        return NULL;
    }

    if (advance(parser)) {
        array_free(parameters, freeParameter);
        return NULL;
    }

    return parameters;
}

Node *parseFunction(Parser *parser, bool isMain) {
    assert(parser != NULL);

    if (advance(parser)) {
        return NULL;
    }

    if (parser->current.type != TT_Identifier || !parser->current.value) {
        reportSyntaxError(parser, "Expected a function name.");
        recoverToNewline(parser);
        return NULL;
    }

    Node *function = node_new(parser, FunctionDeclaration);
    if (!function) {
        return NULL;
    }

    function->function.name = NULL;
    function->function.parameters = NULL;
    function->function.hasReturnType = false;
    function->function.returnType = Type_Int;
    function->function.isMain = isMain;
    function->function.body = NULL;

    function->function.name = string_copy(parser->current.value);
    if (!function->function.name) {
        reportInternalError(parser, "Out of memory.");
        node_free(function);
        return NULL;
    }

    if (advance(parser)) {
        node_free(function);
        return NULL;
    }

    function->function.parameters = parseParameters(parser);
    if (!function->function.parameters) {
        function->function.parameters = NULL;
        node_free(function);
        return NULL;
    }

    if (parser->current.type == TT_Colon) {
        function->function.hasReturnType = true;

        if (advance(parser)) {
            node_free(function);
            return NULL;
        }

        if (!parseType(parser, &function->function.returnType)) {
            node_free(function);
            return NULL;
        }
    }

    if (parser->current.type != TT_Assign) {
        reportSyntaxError(parser, "Expected '=' before the function body.");
        recoverToNewline(parser);
        node_free(function);
        return NULL;
    }

    if (advance(parser)) {
        node_free(function);
        return NULL;
    }

    if (parser->current.type == TT_Newline) {
        function->function.body = parseScope(parser);
    } else {
        function->function.body = parseExpressionBody(parser);
    }
    if (!function->function.body) {
        node_free(function);
        return NULL;
    }

    return function;
}
