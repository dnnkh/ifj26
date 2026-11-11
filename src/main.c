#include <stdio.h>
#include <stdlib.h>

#include "scanner.h"
#include "dString.h"
#include "exitCode.h"
#include "token.h"

#define MAX_ERRORS 10

int main() {
    Scanner *scanner = scanner_new();
    if (!scanner) {
        return InternalError;
    }

    size_t errorCount = 0;
   
    Token token;

    do {
        char *error = scanner_nextToken(scanner, &token);
        if (error != NULL) {
            fprintf(stderr, "%ld:%ld %s\n", token.row, token.column, error);
            errorCount++;

            if (token.value) {
                string_free(token.value);
            }

            if (errorCount >= MAX_ERRORS) {
                exit(LexicalError);
            }
            continue;
        }

        if (token.value) {
            printf("test.scala %ld:%ld %s %s\n", token.row, token.column, TokenTypeToString[token.type], token.value->string);
            string_free(token.value);
        } else {
            printf("test.scala %ld:%ld %s\n", token.row, token.column, TokenTypeToString[token.type]);
        }
    } while (token.type != TT_EndOfFile);

    scanner_free(scanner);

    return 0;
}
