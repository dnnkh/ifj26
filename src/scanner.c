#include "scanner.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "dArray.h"
#include "dString.h"
#include "symtable.h"

#define IS_DIGIT(ch) ((ch) >= '0' && (ch) <= '9')
#define IS_UPPER(ch) ((ch) >= 'A' && (ch) <= 'Z')
#define IS_LOWER(ch) ((ch) >= 'a' && (ch) <= 'z')
#define IS_LETTER(ch) (IS_UPPER(ch) || IS_LOWER(ch))
#define IS_IDENTIFIER_START(ch) (IS_LETTER(ch) || (ch) == '_')
#define IS_IDENTIFIER_CHAR(ch) (IS_IDENTIFIER_START(ch) || IS_DIGIT(ch))
#define IS_INLINE_WHITESPACE(ch) ((ch) == ' ' || (ch) == '\t' || (ch) == '\r' || (ch) == '\v' || (ch) == '\f')
#define IS_NUMBER_START(current, next) (IS_DIGIT(current) || (current == '.' && IS_DIGIT(next)))

typedef enum {
    Valid,
    Invalid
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

static void setToken(Scanner *scanner, Token *token, TokenType type, String *value, bool setCurrentPosition) {
    assert(scanner != NULL);
    assert(token != NULL);

    scanner->token.type = type;
    scanner->token.value = NULL;

    if (setCurrentPosition) {
        scanner->token.row = scanner->row;
        scanner->token.column = scanner->column;
    }

    if (value != NULL) {
        scanner->token.value = string_copy(value);
    }

    *token = scanner->token;
}

static char *errorToken(Scanner *scanner, Token *token, TokenType type, String *value, char *message, bool setCurrentPosition) {
    setToken(scanner, token, type, value, setCurrentPosition);
    return message;
}

static void advance(Scanner *scanner) {
    assert(scanner != NULL);

    scanner->current = scanner->next;
    scanner->next = (char)fgetc(stdin);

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

static bool consumeIf(Scanner *scanner, char expected) {
    assert(scanner != NULL);

    if (scanner->current != expected) {
        return false;
    }

    advance(scanner);
    return true;
}

static void skipLineComment(Scanner *scanner) {
    assert(scanner != NULL);

    advance(scanner);
    advance(scanner);

    while (scanner->reading && scanner->current != '\n') {
        advance(scanner);
    }
}

static char *skipBlockComment(Scanner *scanner, bool *hadNewline) {
    assert(scanner != NULL);
    assert(hadNewline != NULL);

    advance(scanner);
    advance(scanner);

    size_t depth = 1;
    *hadNewline = false;

    // Track whether the comment spans multiple lines.
    while (scanner->reading) {
        if (scanner->current == '/' && scanner->next == '*') {
            depth++;
            advance(scanner);
            advance(scanner);
        } else if (scanner->current == '*' && scanner->next == '/') {
            depth--;
            advance(scanner);
            advance(scanner);

            if (depth == 0) {
                return NULL;
            }
        } else {
            if (scanner->current == '\n') {
                *hadNewline = true;
            }

            advance(scanner);
        }
    }

    return "Unterminated block comment.";
}

static char *skipWhitespace(Scanner *scanner, Token *token) {
    assert(scanner != NULL);
    assert(token != NULL);

    while (scanner->reading) {
        if (IS_INLINE_WHITESPACE(scanner->current)) {
            advance(scanner);
            continue;
        }

        if (scanner->current == '/' && scanner->next == '/') {
            skipLineComment(scanner);
            return NULL;
        }

        if (scanner->current == '/' && scanner->next == '*') {
            size_t row = scanner->row;
            size_t column = scanner->column;
            bool hadNewline = false;
            char *error = skipBlockComment(scanner, &hadNewline);

            if (error != NULL) {
                scanner->token.row = row;
                scanner->token.column = column;
                return errorToken(scanner, token, TT_EndOfFile, NULL, error, false);
            }

            // A multiline comment acts as a line end.
            if (hadNewline) {
                while (scanner->reading && IS_INLINE_WHITESPACE(scanner->current)) {
                    advance(scanner);
                }

                if (scanner->reading && scanner->current != '\n') {
                    return errorToken(scanner, token, TT_EndOfFile, NULL, "Unexpected token after block comment.", true);
                }

                return NULL;
            }

            continue;
        }

        break;
    }

    return NULL;
}

static char *processLineStart(Scanner *scanner, Token *token, bool *producedToken) {
    assert(scanner != NULL);
    assert(token != NULL);
    assert(producedToken != NULL);

    size_t lineIndent = 0;
    bool lineIndentTab = false;

    *producedToken = false;

    // Skip blank lines and measure the indentation
    while (true) {
        lineIndent = 0;
        lineIndentTab = false;

        while (scanner->reading && (scanner->current == ' ' || scanner->current == '\t')) {
            if (scanner->current == '\t') {
                lineIndentTab = true;
            } else {
                lineIndent++;
            }

            advance(scanner);
        }

        char *error = skipWhitespace(scanner, token);
        if (error) {
            return error;
        }

        if (!scanner->reading) {
            return NULL;
        }

        if (scanner->current == '\n') {
            advance(scanner);
            continue;
        }

        break;
    }

    // Tabs are invalid on lines that contain code
    if (lineIndentTab) {
        return errorToken(scanner, token, TT_EndOfFile, NULL, "Tab indentation is not allowed.", true);
    }

    // Find first token on line
    if (!scanner->lineHasToken) {
        size_t top = (size_t)(uintptr_t)array_get(scanner->indentStack, array_length(scanner->indentStack) - 1);

        // A deeper line starts a new block.
        if (lineIndent > top) {
            if (!array_append(scanner->indentStack, (void *)(uintptr_t)lineIndent)) {
                return errorToken(scanner, token, TT_EndOfFile, NULL, "Out of memory.", true);
            }

            scanner->lineHasToken = true;

            setToken(scanner, token, TT_Indent, NULL, true);
            *producedToken = true;
            return NULL;
        }

        // A shallower line closes one or more blocks.
        if (lineIndent < top) {
            size_t count = array_length(scanner->indentStack);

            while (count > 1 &&
                   (size_t)(uintptr_t)array_get(scanner->indentStack, count - 1) > lineIndent) {
                count--;
            }

            if ((size_t)(uintptr_t)array_get(scanner->indentStack, count - 1) != lineIndent) {
                return errorToken(scanner, token, TT_EndOfFile, NULL, "Invalid indentation.", true);
            }

            scanner->remainingUnIndents = array_length(scanner->indentStack) - count;

            while (array_length(scanner->indentStack) > count) {
                array_pop(scanner->indentStack);
            }
            
            setToken(scanner, token, TT_UnIndent, NULL, true);
            *producedToken = true;
            
            scanner->lineHasToken = true;
            scanner->remainingUnIndents--;

            return NULL;
        }

        scanner->lineHasToken = true;
        return NULL;
    }

    // Continuation lines inside parentheses must be indented deeper
    size_t top = (size_t)(uintptr_t)array_get(scanner->indentStack, array_length(scanner->indentStack) - 1);
    if (scanner->bracketDepth > 0 && lineIndent <= top) {
        return errorToken(scanner, token, TT_EndOfFile, NULL, "Invalid indentation.", true);
    }

    return NULL;
}

static char *processIndentation(Scanner *scanner, Token *token, bool *producedToken) {
    assert(scanner != NULL);
    assert(token != NULL);
    assert(producedToken != NULL);

    *producedToken = false;

    while (true) {
        // Return pending UnIndents
        if (scanner->remainingUnIndents > 0) {
            setToken(scanner, token, TT_UnIndent, NULL, true);
            *producedToken = true;

            scanner->remainingUnIndents--;
            
            return NULL;
        }

        // New line found previously, process indentation and find first token
        if (!scanner->lineHasToken) {
            char *error = processLineStart(scanner, token, producedToken);

            if (error != NULL) {
                return error;
            }

            if (*producedToken) {
                return NULL;
            }
        }

        char *error = skipWhitespace(scanner, token);
        if (error) {
            return error;
        }

        // EOF
        if (!scanner->reading) {
            // Reached EOF, output NewLine
            if (scanner->lineHasToken && scanner->bracketDepth == 0) {
                scanner->lineHasToken = false;

                setToken(scanner, token, TT_Newline, NULL, true);
                *producedToken = true;

                return NULL;
            }

            // After EOF, output all remaining UnIndents
            if (array_length(scanner->indentStack) > 1) {
                scanner->remainingUnIndents = array_length(scanner->indentStack) - 1;

                while (array_length(scanner->indentStack) > 1) {
                    array_pop(scanner->indentStack);
                }

                setToken(scanner, token, TT_UnIndent, NULL, true);
                *producedToken = true;
                
                scanner->remainingUnIndents--;

                return NULL;
            }

            return NULL;
        }

        // New line found
        if (scanner->current == '\n') {
            // Check if newline is not in an expression, produce token
            if (scanner->bracketDepth <= 0 && scanner->lineHasToken) {
                scanner->lineHasToken = false;

                setToken(scanner, token, TT_Newline, NULL, true);
                *producedToken = true;

                advance(scanner);

                return NULL;
            }

            advance(scanner);

            // Check the indentation of the next line
            if (scanner->bracketDepth > 0) {
                error = processLineStart(scanner, token, producedToken);
                if (error || *producedToken) {
                    return error;
                }
            }

            continue;
        }

        return NULL;
    }
}

static bool skipDigits(const String *word, size_t *i) {
    assert(word != NULL);
    assert(i != NULL);

    if (*i >= word->length || !IS_DIGIT(word->string[*i])) {
        return false;
    }

    for (; *i < word->length; (*i)++) {
        if (IS_DIGIT(word->string[*i])) {
            continue;
        }

        if (word->string[*i] == '_' &&
            *i + 1 < word->length &&
            IS_DIGIT(word->string[*i + 1])) {
            continue;
        }

        break;
    }

    return true;
}

static Result isWordInteger(Scanner *scanner) {
    assert(scanner != NULL);

    size_t i = 0;

    if (!skipDigits(scanner->word, &i) || i != scanner->word->length) {
        return Invalid;
    }

    if (scanner->word->length > 1 && scanner->word->string[0] == '0') {
        return Invalid;
    }

    return Valid;
}

static Result isWordDouble(Scanner *scanner) {
    assert(scanner != NULL);

    const String *word = scanner->word;

    if (word->length == 0) {
        return Invalid;
    }

    size_t i = 0;

    if (IS_DIGIT(word->string[i])) {
        skipDigits(word, &i);
    } else if (word->string[i] != '.') {
        return Invalid;
    }

    // Collect fractional part
    bool hasDot = false;
    bool hasFractionDigit = false;

    if (i < word->length && word->string[i] == '.') {
        hasDot = true;
        i++;
        hasFractionDigit = skipDigits(word, &i);
    }

    // Collect exponent
    bool hasExponent = false;

    if (i < word->length && (word->string[i] == 'e' || word->string[i] == 'E')) {
        i++;

        if (i < word->length && (word->string[i] == '+' || word->string[i] == '-')) {
            i++;
        }

        if (!skipDigits(word, &i)) {
            return Invalid;
        }

        hasExponent = true;
    }

    if (i < word->length && (word->string[i] == 'd' || word->string[i] == 'D')) {
        i++;
    }

    if (i != word->length) {
        return Invalid;
    }

    if (hasDot) {
        return hasFractionDigit ? Valid : Invalid;
    }

    return hasExponent ? Valid : Invalid;
}

static void collectNumberWord(Scanner *scanner) {
    assert(scanner != NULL);

    string_clear(scanner->word);

    while (scanner->reading) {
        char current = scanner->current;
        size_t length = scanner->word->length;
        char last = length > 0 ? scanner->word->string[length - 1] : '\0';

        if (IS_DIGIT(current) || current == '_' || IS_LETTER(current)) {
            string_appendChar(scanner->word, current);
            advance(scanner);
            continue;
        }

        if (current == '.' && IS_DIGIT(scanner->next)) {
            string_appendChar(scanner->word, current);
            advance(scanner);
            continue;
        }

        if ((current == '+' || current == '-') && (last == 'e' || last == 'E')) {
            string_appendChar(scanner->word, current);
            advance(scanner);
            continue;
        }

        break;
    }
}

static char *classifyNumber(Scanner *scanner, Token *token) {
    assert(scanner != NULL);
    assert(token != NULL);

    if (isWordInteger(scanner) == Valid) {
        setToken(scanner, token, TT_L_Int, scanner->word, false);
        return NULL;
    }

    if (isWordDouble(scanner) == Valid) {
        setToken(scanner, token, TT_L_Double, scanner->word, false);
        return NULL;
    }

    return errorToken(scanner, token, TT_L_Int, scanner->word, "Invalid number literal.", false);
}

static char *collectIdentifier(Scanner *scanner, Token *token) {
    assert(scanner != NULL);
    assert(token != NULL);

    string_clear(scanner->word);

    while (scanner->reading && IS_IDENTIFIER_CHAR(scanner->current)) {
        string_appendChar(scanner->word, scanner->current);
        advance(scanner);
    }

    if (scanner->word->length == 1 && scanner->word->string[0] == '_') {
        return errorToken(scanner, token, TT_Identifier, scanner->word, "Invalid identifier.", false);
    }

    TokenType keywordType = (TokenType)symtable_get(scanner->keywords, scanner->word->string);
    if (keywordType != 0) {
        setToken(scanner, token, keywordType, NULL, false);
    } else {
        setToken(scanner, token, TT_Identifier, scanner->word, false);
    }

    return NULL;
}

static char *collectTag(Scanner *scanner, Token *token) {
    assert(scanner != NULL);
    assert(token != NULL);

    string_clear(scanner->word);
    string_appendChar(scanner->word, scanner->current);
    advance(scanner);

    if (!scanner->reading || !IS_IDENTIFIER_START(scanner->current)) {
        return errorToken(scanner, token, TT_Tag, scanner->word, "Invalid tag.", false);
    }

    while (scanner->reading && IS_IDENTIFIER_CHAR(scanner->current)) {
        string_appendChar(scanner->word, scanner->current);
        advance(scanner);
    }

    if (scanner->word->length == 2 && scanner->word->string[1] == '_') {
        return errorToken(scanner, token, TT_Tag, scanner->word, "Invalid tag.", false);
    }

    setToken(scanner, token, TT_Tag, scanner->word, false);
    return NULL;
}

static char *collectSingleLineString(Scanner *scanner, Token *token) {
    assert(scanner != NULL);
    assert(token != NULL);

    while (scanner->reading) {
        if (scanner->current == '"') {
            string_appendChar(scanner->word, scanner->current);
            advance(scanner);
            setToken(scanner, token, TT_L_String, scanner->word, false);
            return NULL;
        }

        if (scanner->current == '\n') {
            return errorToken(scanner, token, TT_L_String, scanner->word, "Unterminated string literal.", false);
        }

        // Escape sequence
        if (scanner->current == '\\') {
            string_appendChar(scanner->word, scanner->current);
            advance(scanner);

            if (!scanner->reading) {
                return errorToken(scanner, token, TT_L_String, scanner->word, "Unterminated string literal.", false);
            }

            if (scanner->current == '\\' || scanner->current == '"' || scanner->current == 'n' || scanner->current == 'r' || scanner->current == 't') {
                string_appendChar(scanner->word, scanner->current);
                advance(scanner);
                continue;
            } else {
                string_appendChar(scanner->word, scanner->current);
                advance(scanner);
                return errorToken(scanner, token, TT_L_String, scanner->word, "Invalid escape sequence.", false);
            }
        }

        string_appendChar(scanner->word, scanner->current);
        advance(scanner);
    }

    return errorToken(scanner, token, TT_L_String, scanner->word, "Unterminated string literal.", false);
}

static char *collectMultilineString(Scanner *scanner, Token *token) {
    assert(scanner != NULL);
    assert(token != NULL);

    while (scanner->reading) {
        if (scanner->current == '"' && scanner->next == '"') {
            string_appendChar(scanner->word, scanner->current);
            advance(scanner);

            if (scanner->current == '"' && scanner->next == '"') {
                string_appendChar(scanner->word, scanner->current);
                advance(scanner);
                string_appendChar(scanner->word, scanner->current);
                advance(scanner);

                setToken(scanner, token, TT_L_String, scanner->word, false);
                return NULL;
            }

            string_appendChar(scanner->word, scanner->current);
            advance(scanner);
            continue;
        }

        string_appendChar(scanner->word, scanner->current);
        advance(scanner);
    }

    return errorToken(scanner, token, TT_L_String, scanner->word, "Unterminated string literal.", false);
}

static char *collectString(Scanner *scanner, Token *token) {
    assert(scanner != NULL);
    assert(token != NULL);
    assert(scanner->current == '"');

    string_clear(scanner->word);
    string_appendChar(scanner->word, scanner->current);
    advance(scanner);

    if (scanner->reading && scanner->current == '"' && scanner->next == '"') {
        string_appendChar(scanner->word, scanner->current);
        advance(scanner);
        string_appendChar(scanner->word, scanner->current);
        advance(scanner);
        return collectMultilineString(scanner, token);
    }

    return collectSingleLineString(scanner, token);
}

static char *collectDelimiter(Scanner *scanner, Token *token) {
    assert(scanner != NULL);
    assert(token != NULL);

    TokenType type;

    switch (scanner->current) {
        case ':':
            type = TT_Colon;
            advance(scanner);
            break;

        case '.':
            type = TT_Dot;
            advance(scanner);
            break;

        case '(':
            advance(scanner);

            // () is a unit literal, not a bracket.
            if (consumeIf(scanner, ')')) {
                type = TT_L_Unit;
            } else {
                scanner->bracketDepth++;
                type = TT_LeftParenthesis;
            }

            break;

        case ')':
            type = TT_RightParenthesis;

            if (scanner->bracketDepth > 0) {
                scanner->bracketDepth--;
            }

            advance(scanner);
            break;

        case ',':
            type = TT_Comma;
            advance(scanner);
            break;

        case ';':
            type = TT_Semicolon;
            advance(scanner);
            break;

        case '!':
            advance(scanner);
            type = consumeIf(scanner, '=') ? TT_OP_NotEqual : TT_ExclamationMark;
            break;

        case '=':
            advance(scanner);
            type = consumeIf(scanner, '=') ? TT_OP_Equal : TT_Assign;
            break;

        case '+':
            type = TT_OP_Plus;
            advance(scanner);
            break;

        case '-':
            type = TT_OP_Minus;
            advance(scanner);
            break;

        case '<':
            advance(scanner);
            type = consumeIf(scanner, '=') ? TT_OP_LowerEqual : TT_OP_Lower;
            break;

        case '>':
            advance(scanner);
            type = consumeIf(scanner, '=') ? TT_OP_GreaterEqual : TT_OP_Greater;
            break;

        case '*':
            type = TT_OP_Star;
            advance(scanner);
            break;

        case '/':
            type = TT_OP_Backslash;
            advance(scanner);
            break;

        default:
            advance(scanner);
            return errorToken(scanner, token, TT_EndOfFile, NULL, "Unknown character.", false);
    }

    setToken(scanner, token, type, NULL, false);
    return NULL;
}

Scanner *scanner_new() {
    Scanner *scanner = malloc(sizeof(Scanner));
    if (!scanner) {
        return NULL;
    }

    scanner->reading = true;
    scanner->row = 1;
    scanner->column = 0;

    scanner->lineHasToken = false;
    scanner->bracketDepth = 0;
    scanner->remainingUnIndents = 0;

    scanner->indentStack = array_new(3);
    if (!scanner->indentStack) {
        free(scanner);
        return NULL;
    }

    if (!array_append(scanner->indentStack, (void *)(uintptr_t)0)) {
        array_free(scanner->indentStack, NULL);
        free(scanner);
        return NULL;
    }

    scanner->word = string_new(16);
    if (!scanner->word) {
        array_free(scanner->indentStack, NULL);
        free(scanner);
        return NULL;
    }

    if (!initKeywordsTable(scanner)) {
        string_free(scanner->word);
        array_free(scanner->indentStack, NULL);
        free(scanner);
        return NULL;
    }

    scanner->token.type = TT_EndOfFile;
    scanner->token.value = NULL;
    scanner->token.row = 1;
    scanner->token.column = 0;

    scanner->next = (char)fgetc(stdin);
    advance(scanner);

    return scanner;
}

void scanner_free(Scanner *scanner) {
    assert(scanner != NULL);

    string_free(scanner->word);
    symtable_free(scanner->keywords);
    array_free(scanner->indentStack, NULL);
    free(scanner);
}

char *scanner_nextToken(Scanner *scanner, Token *token) {
    assert(scanner != NULL);
    assert(token != NULL);

    bool producedToken = false;
    char *error = processIndentation(scanner, token, &producedToken);
    if (error != NULL || producedToken) {
        return error;
    }

    scanner->token.row = scanner->row;
    scanner->token.column = scanner->column;

    if (!scanner->reading) {
        setToken(scanner, token, TT_EndOfFile, NULL, false);
        return NULL;
    }

    if (IS_NUMBER_START(scanner->current, scanner->next)) {
        collectNumberWord(scanner);
        return classifyNumber(scanner, token);
    }

    if (IS_IDENTIFIER_START(scanner->current)) {
        return collectIdentifier(scanner, token);
    }

    if (scanner->current == '@') {
        return collectTag(scanner, token);
    }

    if (scanner->current == '"') {
        return collectString(scanner, token);
    }

    return collectDelimiter(scanner, token);
}
