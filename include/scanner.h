/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  scanner.h - lexikální analyzátor (rozhraní)
 * Autor:   Daniel Nos (xnosda00)
 */

#ifndef _SCANNER_H_
#define _SCANNER_H_

#include <stddef.h>
#include <stdbool.h>
#include "dArray.h"
#include "dString.h"
#include "token.h"
#include "hashmap.h"

typedef struct {
    HashMap *keywords;

    bool reading;

    size_t row;
    size_t column;

    char current;
    char next;
    String *word;

    bool lineHasToken;
    int bracketDepth;

    Array *indentStack;
    size_t remainingUnIndents;

    Token token;
} Scanner;

Scanner *scanner_new();
void scanner_free(Scanner *scanner);
char *scanner_nextToken(Scanner *scanner, Token *token);

#endif
