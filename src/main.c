#include <stdio.h>
#include <stdlib.h>

#include "scanner.h"
#include "dString.h"

int main() {
    Scanner *scanner = scanner_new();
    if (!scanner) {
        return 99;
    }

    Token token = scanner_nextToken(scanner);

    while (token.type != TT_EndOfFile) {
        printf("%s\n", token.value->string);

        if (token.value) {
            string_free(token.value);
        }

        token = scanner_nextToken(scanner);
    }

    scanner_free(scanner);

    return 0;
}
