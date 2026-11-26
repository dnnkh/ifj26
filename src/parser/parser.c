/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  parser.c - syntaktický analyzátor (rekurzivní sestup)
 * Autor:   Daniel Nos (xnosda00)
 */

#include "parser_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

Parser* parser_new(size_t maxErrors)
{
    assert(maxErrors > 0);

    Parser* parser = malloc(sizeof(Parser));
    if (!parser) {
        return NULL;
    }

    parser->errorCount = 0;
    parser->maxErrors = maxErrors;
    parser->result = ParserResult_OK;

    parser->current = (Token) { TT_EndOfFile, NULL, 0, 0 };
    parser->next = (Token) { TT_EndOfFile, NULL, 0, 0 };

    parser->scanner = scanner_new();
    if (!parser->scanner) {
        free(parser);
        return NULL;
    }

    return parser;
}

void parser_free(Parser* parser)
{
    assert(parser != NULL);

    if (!parser) {
        return;
    }

    if (parser->current.value) {
        string_free(parser->current.value);
    }

    if (parser->next.value) {
        string_free(parser->next.value);
    }

    scanner_free(parser->scanner);
    free(parser);
}

static bool recordError(Parser* parser, ParserResult error, size_t row, size_t column, char* message)
{
    assert(parser != NULL);
    assert(message != NULL);

    fprintf(stderr, "%zu:%zu %s\n", row, column, message);
    parser->errorCount++;

    if (error == ParserResult_InternalError || parser->result == ParserResult_OK || (parser->result == ParserResult_SyntaxError && error == ParserResult_LexicalError)) {
        parser->result = error;
    }

    return error == ParserResult_InternalError || parser->errorCount >= parser->maxErrors;
}

bool parserShouldStop(Parser* parser)
{
    assert(parser != NULL);

    return parser->result == ParserResult_InternalError || parser->errorCount >= parser->maxErrors;
}

static bool scanToken(Parser* parser, Token* token)
{
    assert(parser != NULL);
    assert(token != NULL);

    if (token->value) {
        string_free(token->value);
        token->value = NULL;
    }

    char* error = scanner_nextToken(parser->scanner, token);
    if (error) {
        bool stop = recordError(parser, ParserResult_LexicalError, token->row, token->column, error);

        if (token->value) {
            string_free(token->value);
            token->value = NULL;
        }

        return stop;
    }

    return false;
}

static bool scanNextToken(Parser* parser)
{
    assert(parser != NULL);

    while (true) {
        if (scanToken(parser, &parser->next)) {
            return true;
        }

        if (parser->next.type != TT_Error) {
            return false;
        }
    }
}

bool advance(Parser* parser)
{
    assert(parser != NULL);

    if (parserShouldStop(parser)) {
        return true;
    }

    if (parser->current.value) {
        string_free(parser->current.value);
    }

    parser->current = parser->next;
    parser->next.value = NULL;

    return scanNextToken(parser);
}

static bool skipTo(Parser* parser, TokenType type)
{
    assert(parser != NULL);

    while (parser->current.type != type && parser->current.type != TT_EndOfFile) {
        if (advance(parser)) {
            return true;
        }
    }

    if (advance(parser)) {
        return true;
    }

    return false;
}

static bool checkProlog(Parser* parser)
{
    assert(parser != NULL);

    while (parser->current.type == TT_Newline) {
        if (advance(parser)) {
            return true;
        }
    }

    // Import
    size_t startRow, startColumn;

    if (parser->current.type == TT_K_import) {
        startRow = parser->current.row;
        startColumn = parser->current.column;

        if (advance(parser)) {
            return true;
        }
    } else {
        recordError(parser, ParserResult_SyntaxError, parser->current.row, parser->current.column, "Expected prolog on first line.");
        if (skipTo(parser, TT_Newline)) {
            return true;
        }
        return false;
    }

    // "ifj26"
    if (parser->current.type == TT_Identifier && !parser->current.value) {
        recordError(parser, ParserResult_InternalError, parser->current.row, parser->current.column, "Out of memory.");
        return true;
    }

    if (parser->current.type == TT_Identifier && string_compare(parser->current.value, "ifj26")) {
        if (advance(parser)) {
            return true;
        }
    } else {
        recordError(parser, ParserResult_SyntaxError, startRow, startColumn, "Invalid prolog.");
        if (skipTo(parser, TT_Newline)) {
            return true;
        }
        return false;
    }

    // .
    if (parser->current.type == TT_Dot) {
        if (advance(parser)) {
            return true;
        }
    } else {
        recordError(parser, ParserResult_SyntaxError, startRow, startColumn, "Invalid prolog.");
        if (skipTo(parser, TT_Newline)) {
            return true;
        }
        return false;
    }

    // *
    if (parser->current.type == TT_OP_Star) {
        if (advance(parser)) {
            return true;
        }
    } else {
        recordError(parser, ParserResult_SyntaxError, startRow, startColumn, "Invalid prolog.");
        if (skipTo(parser, TT_Newline)) {
            return true;
        }
        return false;
    }

    return false;
}

bool reportSyntaxError(Parser* parser, char* message)
{
    return recordError(parser, ParserResult_SyntaxError, parser->current.row, parser->current.column, message);
}

bool reportInternalError(Parser* parser, char* message)
{
    recordError(parser, ParserResult_InternalError, parser->current.row, parser->current.column, message);
    return true;
}

String* copyTokenValue(Parser* parser, Token* token)
{
    assert(parser != NULL);
    assert(token != NULL);

    if (!token->value) {
        reportInternalError(parser, "Out of memory.");
        return NULL;
    }

    String* value = string_copy(token->value);
    if (!value) {
        reportInternalError(parser, "Out of memory.");
        return NULL;
    }

    return value;
}

bool recoverToNewline(Parser* parser)
{
    while (parser->current.type != TT_Newline && parser->current.type != TT_EndOfFile) {
        if (advance(parser)) {
            return true;
        }
    }

    return false;
}

static bool parseProgram(Parser* parser, Program* program)
{
    while (parser->current.type != TT_EndOfFile) {
        if (parser->result == ParserResult_InternalError || parser->errorCount >= parser->maxErrors) {
            return true;
        }

        // Skip empty lines
        while (parser->current.type == TT_Newline || parser->current.type == TT_Indent || parser->current.type == TT_UnIndent) {
            if (advance(parser)) {
                return true;
            }
        }

        if (parser->current.type == TT_EndOfFile) {
            break;
        }

        bool isMain = false;
        if (parser->current.type == TT_Tag) {
            if (parser->current.value && string_compare(parser->current.value, "@main")) {
                isMain = true;
            } else {
                reportSyntaxError(parser, "Expected the @main tag.");
                if (parserShouldStop(parser)) {
                    return true;
                }
            }

            if (advance(parser)) {
                return true;
            }

            while (parser->current.type == TT_Newline) {
                if (advance(parser)) {
                    return true;
                }
            }
        }

        if (parser->current.type != TT_K_def) {
            reportSyntaxError(parser, "Expected a function definition.");
            if (recoverToNewline(parser)) {
                return true;
            }
            continue;
        }

        Node* function = parseFunction(parser, isMain);
        if (!function) {
            if (parserShouldStop(parser)) {
                return true;
            }
            continue;
        }

        if (isMain) {
            program->mainFunctionIndex = (int)array_length(program->globalScope.scope.statements);
        }

        if (!array_append(program->globalScope.scope.statements, function)) {
            node_free(function);
            return reportInternalError(parser, "Out of memory.");
        }
    }

    return false;
}

ParserResult parser_parse(Parser* parser, Program* program)
{
    assert(parser != NULL);
    assert(program != NULL);

    program->globalScope.type = Scope;
    program->globalScope.scope.statements = array_new(8);
    program->mainFunctionIndex = -1;

    if (!program->globalScope.scope.statements) {
        recordError(parser, ParserResult_InternalError, 0, 0, "Out of memory.");
        return parser->result;
    }

    if (scanNextToken(parser)) {
        return parser->result;
    }

    if (advance(parser)) {
        return parser->result;
    }

    if (checkProlog(parser)) {
        return parser->result;
    }

    if (parseProgram(parser, program)) {
        return parser->result;
    }

    return parser->result;
}
