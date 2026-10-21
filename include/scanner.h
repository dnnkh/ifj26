#ifndef _SCANNER_H_
#define _SCANNER_H_

#include <stddef.h>
#include <stdbool.h>

typedef struct {
    size_t row;
    size_t column;
    size_t length;
} Scanner;

void scanner_init(Scanner *scanner);

#endif
