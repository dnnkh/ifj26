#include "scanner.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "dString.h"

#define IS_WHITESPACE(ch) (ch == ' ' || ch == EOF || (ch >= '\t' && ch <= '\r'))
#define IS_DELIMITER(ch) (IS_WHITESPACE(ch) || (ch >= '(' && ch <= '/') || (ch >= '<' && ch <= '>') || ch == ':' || ch == '"' || ch == '!')

static void setToken(Scanner *scanner, TokenType type, String *value) {
    scanner->token.type = type;

    if (value == NULL) {
        scanner->token.value = NULL;
    } else {
        scanner->token.value = string_copy(value);
    }
}

static void next(Scanner *scanner) {
    scanner->current = scanner->next;
    scanner->next = fgetc(stdin);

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

static void skipComment(Scanner *scanner) {
    assert(scanner != NULL);

    next(scanner);
    next(scanner);

    while (scanner->reading && scanner->current != '\n') {
        next(scanner);
    }
}

static void collectDelimiter(Scanner *scanner) {
    scanner->token.row = scanner->row;
    scanner->token.column = scanner->column;

    TokenType type;
    String *value = NULL;

    switch (scanner->current) {
        case ':':
            type = TT_Colon;
            next(scanner);
            break;

        case '.':
            type = TT_Dot;
            next(scanner);
            break;

        case '(':
            type = TT_LeftParenthesis;
            next(scanner);
            break;

        case ')':
            type = TT_RightParenthesis;
            next(scanner);
            break;

        case '!':
            type = TT_ExclamationMark;
            next(scanner);
            if (scanner->current == '=') {
                type = TT_OP_NotEqual;
                next(scanner);
            }
            break;

        case '=':
            type = TT_Assign;
            next(scanner);
            if (scanner->current == '=') {
                type = TT_OP_Equal;
                next(scanner);
            }
            break;

        case '+':
            type = TT_OP_Plus;
            next(scanner);
            break;

        case '-':
            type = TT_OP_Minus;
            next(scanner);
            break;

        case '<':
            type = TT_OP_Lower;
            next(scanner);
            if (scanner->current == '=') {
                type = TT_OP_LowerEqual;
                next(scanner);
            }
            break;

        case '>':
            type = TT_OP_Greater;
            next(scanner);
            if (scanner->current == '=') {
                type = TT_OP_GreaterEqual;
                next(scanner);
            }
            break;

        case '*':
            type = TT_OP_Star;
            next(scanner);
            break;

        case '/':
            type = TT_OP_Backslash;
            next(scanner);
            break;

        case '"':
            type = TT_L_String;
            
            string_clear(scanner->word);
            string_appendChar(scanner->word, (char)scanner->current);
            next(scanner);

            while (scanner->reading && scanner->current != '"') {
                string_appendChar(scanner->word, (char)scanner->current);

                // Collect escape sequences
                if (scanner->current == '\\') {
                    next(scanner);
                    if (!scanner->reading) {
                        break;
                    }
                    string_appendChar(scanner->word, (char)scanner->current);
                }

                next(scanner);
            }

            if (scanner->reading && scanner->current == '"') {
                string_appendChar(scanner->word, (char)scanner->current);
                next(scanner);
            }

            value = scanner->word;
            break;

        default:
            type = TT_Identifier;
            next(scanner);
            break;
    }

    setToken(scanner, type, value);
}

Scanner* scanner_new() {
    Scanner *scanner = malloc(sizeof(Scanner));
    if (!scanner) {
        return NULL;
    }

    scanner->reading = true;

    scanner->row = 1;
    scanner->column = 0;

    scanner->word = string_new(16);
    if (!scanner->word) {
        free(scanner);
        return NULL;
    }

    scanner->token.type = TT_EndOfFile;
    scanner->token.value = NULL;
    scanner->token.row = 1;
    scanner->token.column = 0;

    scanner->next = fgetc(stdin);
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

    bool foundToken = false;

    while (!foundToken) {
        foundToken = true;

        // Skip whitespace
        while (scanner->reading && IS_WHITESPACE(scanner->current)) {
            next(scanner);
        }

        if (!scanner->reading) {
            setToken(scanner, TT_EndOfFile, NULL);
            return scanner->token;
        }

        // Skip comments
        if (scanner->current == '/' && scanner->next == '/') {
            skipComment(scanner);
            foundToken = false;
        }
    }

    scanner->token.row = scanner->row;
    scanner->token.column = scanner->column;

    // Collect delimiters
    if (IS_DELIMITER(scanner->current)) {
        collectDelimiter(scanner);
        return scanner->token;
    }

    // Collect token
    string_clear(scanner->word);

    while (scanner->reading && !IS_DELIMITER(scanner->current)) {
        string_appendChar(scanner->word, (char)scanner->current);
        next(scanner);
    }

    setToken(scanner, TT_Identifier, scanner->word);

    return scanner->token;
}
