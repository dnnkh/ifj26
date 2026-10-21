#include "scanner.h"

#include <assert.h>
#include <stdbool.h>

void scanner_init(Scanner *scanner) {
    assert(scanner != NULL);

    scanner->row = 0;
    scanner->column = 0;
    scanner->length = 0;
}

void scanner_nextToken(Scanner *scanner) {

}
