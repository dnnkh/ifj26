#include <stdio.h>
#include <stdlib.h>

#include "scanner.h"
#include "dString.h"
#include "exitCode.h"
#include "token.h"

int main() {
    Scanner *scanner = scanner_new();
    if (!scanner) {
        return InternalError;
    }

    Token token = scanner_nextToken(scanner);

    while (token.type != TT_EndOfFile) {
        if (token.value) {
            printf("test.scala %ld:%ld %s %s\n", token.row, token.column, TokenTypeToString[token.type], token.value->string);
            string_free(token.value);
        } else {
            printf("test.scala %ld:%ld %s\n", token.row, token.column, TokenTypeToString[token.type]);
        }

        token = scanner_nextToken(scanner);
    }

    scanner_free(scanner);

    return 0;
}
