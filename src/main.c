/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  main.c - hlavní program překladače
 * Autoři:  Daniel Nos (xnosda00)
 *          Mariana Akhmetshina (xakhmem00)
 */

#include <stdio.h>
#include <stdlib.h>

#include "debug.h"
#include "exitCode.h"
#include "parser.h"
#include "semantic.h"
#include "generator.h"

#define MAX_ERRORS 10

int main(void) {
    Parser *parser = parser_new(MAX_ERRORS);
    if (!parser) {
        fprintf(stderr, "Failed to allocate memory.\n");
        return InternalError;
    }

    Program program;
    ParserResult parsed = parser_parse(parser, &program);

    int exitCode = OK;
    switch (parsed) {
        case ParserResult_OK:
            exitCode = semantic_check(&program);
            if (exitCode == OK && !generateCode(&program)) {
                exitCode = InternalError;
            }
            break;
        case ParserResult_LexicalError:
            exitCode = LexicalError;
            break;
        case ParserResult_SyntaxError:
            exitCode = SyntaxError;
            break;
        case ParserResult_InternalError:
            exitCode = InternalError;
            break;
    }

    program_clear(&program);
    parser_free(parser);
    return exitCode;
}
