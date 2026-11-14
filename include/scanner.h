#ifndef _SCANNER_H_
#define _SCANNER_H_

#include <stddef.h>
#include <stdbool.h>
#include "dString.h"
#include "token.h"
#include "symtable.h"

typedef struct {
    SymTable *keywords;

    bool reading;

    size_t row;
    size_t column;

    char current;
    char next;
    String *word;

    Token token;
} Scanner;

Scanner *scanner_new(void);
void scanner_free(Scanner *scanner);
char *scanner_nextToken(Scanner *scanner, Token *token);

#endif
