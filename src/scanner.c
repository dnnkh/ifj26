#include "scanner.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "dString.h"

#define IS_WHITESPACE(ch) (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\f' || ch == '\v')

static void setToken(Scanner *scanner, TokenType type, String *value) {
    scanner->token.type = type;

    if (value == NULL) {
        scanner->token.value = NULL;
    } else {
        scanner->token.value = string_copy(value);
    }
}

static void next(Scanner *scanner) {
    scanner->current = fgetc(stdin);

    if (scanner->current == EOF) {
        scanner->reading = false;
        return;
    }

    if (scanner->current == '\n') {
        scanner->row++;
        scanner->column = 0;
    } else {
        scanner->column++;
    }
}

Scanner* scanner_new() {
    Scanner *scanner = malloc(sizeof(Scanner));
    if (!scanner) {
        return NULL;
    }

    scanner->reading = true;

    scanner->row = 0;
    scanner->column = 0;

    scanner->word = string_new(16);
    if (!scanner->word) {
        free(scanner);
        return NULL;
    }

    scanner->token.type = TT_EndOfFile;
    scanner->token.value = NULL;

    next(scanner);

    return scanner;
}

void scanner_free(Scanner *scanner) {
    assert(scanner != NULL);

    string_free(scanner->word);
    free(scanner);
}

Token scanner_nextToken(Scanner *scanner) {
    assert(scanner != NULL);

    while (scanner->reading && IS_WHITESPACE(scanner->current)) {
        next(scanner);
    }

    if (!scanner->reading) {
        setToken(scanner, TT_EndOfFile, NULL);
        return scanner->token;
    }

    string_clear(scanner->word);

    while (scanner->reading && !IS_WHITESPACE(scanner->current)) {
        string_appendChar(scanner->word, scanner->current);
        next(scanner);
    }

    setToken(scanner, TT_Identifier, scanner->word);

    return scanner->token;
}
