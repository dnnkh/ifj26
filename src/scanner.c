#include "scanner.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "dString.h"
#include "symtable.h"

#define IS_WHITESPACE(ch) (ch == ' ' || ch == EOF || (ch >= '\t' && ch <= '\r'))
#define IS_DELIMITER(ch) (IS_WHITESPACE(ch) || (ch >= '(' && ch <= '/') || (ch >= '<' && ch <= '>') || ch == ':' || ch == '"' || ch == '!')
#define IS_DIGIT(ch) (ch >= '0' && ch <= '9')

typedef enum {
    Valid,
    Invalid,
    DifferentType
} Result;

static const char *keywords[] = {
    "def", "do", "Double", "else", "if", "import", "Int", "return", "String", "then", "Unit",
    "val", "var", "while", "Boolean", "case", "class", "extension", "for", "List", "match", "type"
};

static const TokenType keywordTypes[] = {
    TT_K_def, TT_K_do, TT_K_Double, TT_K_else, TT_K_if, TT_K_import, TT_K_Int, TT_K_return, TT_K_String,
    TT_K_then, TT_K_Unit, TT_K_val, TT_K_var, TT_K_while, TT_K_Boolean, TT_K_case, TT_K_class, TT_K_extension,
    TT_K_for, TT_K_List, TT_K_match, TT_K_type
};

static bool initKeywordsTable(Scanner *scanner) {
    assert(scanner != NULL);

    scanner->keywords = symtable_new();
    if (!scanner->keywords) {
        return false;
    }

    for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++) {
        if (!symtable_insert(scanner->keywords, keywords[i], (void *)keywordTypes[i])) {
            symtable_free(scanner->keywords);
            return false;
        }
    }

    return true;
}

static void setToken(Scanner *scanner, Token *token, TokenType type, String *value) {
    assert(scanner != NULL);

    scanner->token.type = type;

    if (value == NULL) {
        scanner->token.value = NULL;
    } else {
        scanner->token.value = string_copy(value);
    }

    *token = scanner->token;
}

static void next(Scanner *scanner) {
    assert(scanner != NULL);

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

// Skips digits, returns true if at least one found.
static bool skipDigits(Scanner *scanner, size_t *i) {
    bool sawDigit = false;

    while (*i < scanner->word->length && (IS_DIGIT(scanner->word->string[*i]) || scanner->word->string[*i] == '_')) {
        if (IS_DIGIT(scanner->word->string[*i])) {
            sawDigit = true;
        }

        (*i)++;
    }

    return sawDigit;
}

static Result isWordInteger(Scanner *scanner) {
    if (!IS_DIGIT(scanner->word->string[0])) {
        return DifferentType;
    }

    size_t i = 0;
    skipDigits(scanner, &i);

    if (i != scanner->word->length) {
        return DifferentType;
    }

    if (scanner->word->string[0] != '0') {
        return Valid;
    }

    size_t zeroCount = 0;

    for (i = 0; i < scanner->word->length; i++) {
        if (scanner->word->string[i] == '0') {
            zeroCount++;
        }
    }

    if (scanner->word->string[i] != '0' && zeroCount > 1) {
        return Invalid;
    }

    return Valid;
}

static Result isWordDouble(Scanner *scanner) {
    size_t i = 0;

    if (IS_DIGIT(scanner->word->string[i])) {
        skipDigits(scanner, &i);
    } else if (scanner->word->string[i] != '.') {
        return DifferentType;
    }

    // Check fractional segment
    bool hasDot = false;
    bool hasFractionDigit = false;

    if (i < scanner->word->length && scanner->word->string[i] == '.') {
        hasDot = true;
        i++;
        hasFractionDigit = skipDigits(scanner, &i);
    }
    
    // Check exponent
    bool hasExponent = false;

    if (i < scanner->word->length && (scanner->word->string[i] == 'e' || scanner->word->string[i] == 'E')) {
        hasExponent = true;
        i++;

        if (i < scanner->word->length && (scanner->word->string[i] == '+' || scanner->word->string[i] == '-')) {
            i++;
        }

        if (!skipDigits(scanner, &i)) {
            return Invalid;
        }
    }

    // D/d suffix
    if (i < scanner->word->length && (scanner->word->string[i] == 'd' || scanner->word->string[i] == 'D')) {
        i++;
    }

    // Remaining symbols
    if (i != scanner->word->length) {
        return Invalid;
    }

    // Check valid options
    if (hasDot) {
        if (hasFractionDigit) {
            return Valid;
        } else {
            return Invalid;
        } 
    } else if (hasExponent) {
        return Valid;
    }

    return Invalid;
}

static void collectDelimiter(Scanner *scanner, Token *token) {
    assert(scanner != NULL);

    scanner->token.row = scanner->row;
    scanner->token.column = scanner->column;

    String *value = NULL;

    switch (scanner->current) {
        case ':':
            scanner->token.type = TT_Colon;
            next(scanner);
            break;

        case '.':
            scanner->token.type = TT_Dot;
            next(scanner);
            break;

        case '(':
            scanner->token.type = TT_LeftParenthesis;
            next(scanner);
            break;

        case ')':
            scanner->token.type = TT_RightParenthesis;
            next(scanner);
            break;

        case '!':
            scanner->token.type = TT_ExclamationMark;
            next(scanner);
            if (scanner->current == '=') {
                scanner->token.type = TT_OP_NotEqual;
                next(scanner);
            }
            break;

        case '=':
            scanner->token.type = TT_Assign;
            next(scanner);
            if (scanner->current == '=') {
                scanner->token.type = TT_OP_Equal;
                next(scanner);
            }
            break;

        case '+':
            scanner->token.type = TT_OP_Plus;
            next(scanner);
            break;

        case '-':
            scanner->token.type = TT_OP_Minus;
            next(scanner);
            break;

        case '<':
            scanner->token.type = TT_OP_Lower;
            next(scanner);
            if (scanner->current == '=') {
                scanner->token.type = TT_OP_LowerEqual;
                next(scanner);
            }
            break;

        case '>':
            scanner->token.type = TT_OP_Greater;
            next(scanner);
            if (scanner->current == '=') {
                scanner->token.type = TT_OP_GreaterEqual;
                next(scanner);
            }
            break;

        case '*':
            scanner->token.type = TT_OP_Star;
            next(scanner);
            break;

        case '/':
            scanner->token.type = TT_OP_Backslash;
            next(scanner);
            break;

        case '"':
            scanner->token.type = TT_L_String;
            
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
            scanner->token.type = TT_Identifier;
            next(scanner);
            break;
    }

    setToken(scanner, token, scanner->token.type, value);
}

static char *classifyToken(Scanner *scanner, Token *token) {
    // Keyword
    TokenType keywordType = (TokenType)symtable_get(scanner->keywords, scanner->word->string);
    if (keywordType != 0) {
        setToken(scanner, token, keywordType, NULL);
        return NULL;
    }

    // Integer
    Result result = isWordInteger(scanner);
    if (result == Valid) {
        setToken(scanner, token, TT_L_Int, scanner->word);
        return NULL;
    } else if (result == Invalid) {
        setToken(scanner, token, TT_L_Int, scanner->word);
        return "Invalid integer literal.";
    }

    // Double
    result = isWordDouble(scanner);
    if (result == Valid) {
        setToken(scanner, token, TT_L_Double, scanner->word);
        return NULL;
    } else if (result == Invalid) {
        setToken(scanner, token, TT_L_Double, scanner->word);
        return "Invalid double literal.";
    }

    // Tag
    if (scanner->word->string[0] == '@') {
        setToken(scanner, token, TT_Tag, scanner->word);
        return NULL;
    }

    setToken(scanner, token, TT_Identifier, scanner->word);
    return NULL;
}

Scanner* scanner_new() {
    Scanner *scanner = malloc(sizeof(Scanner));
    if (!scanner) {
        return NULL;
    }

    scanner->reading = true;
    
    scanner->word = string_new(16);
    if (!scanner->word) {
        free(scanner);
        return NULL;
    }

    if (!initKeywordsTable(scanner)) {
        string_free(scanner->word);
        free(scanner);
        return NULL;
    }
    
    scanner->row = 1;
    scanner->column = 0;
    scanner->token.type = TT_EndOfFile;
    scanner->token.value = NULL;

    scanner->next = fgetc(stdin);
    next(scanner);

    return scanner;
}

void scanner_free(Scanner *scanner) {
    assert(scanner != NULL);

    string_free(scanner->word);
    symtable_free(scanner->keywords);
    free(scanner);
}

char* scanner_nextToken(Scanner *scanner, Token *token) {
    assert(scanner != NULL);

    bool foundToken = false;

    while (!foundToken) {
        foundToken = true;

        // Skip whitespace
        while (scanner->reading && IS_WHITESPACE(scanner->current)) {
            next(scanner);
        }

        if (!scanner->reading) {
            setToken(scanner, token, TT_EndOfFile, NULL);
            return NULL;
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
        collectDelimiter(scanner, token);
        return NULL;
    }

    // Collect token
    string_clear(scanner->word);

    while (scanner->reading && !IS_DELIMITER(scanner->current)) {
        string_appendChar(scanner->word, (char)scanner->current);
        next(scanner);
    }

    return classifyToken(scanner, token);
}
