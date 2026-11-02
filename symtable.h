/*
 * Projekt: IFJ26
 * Soubor:  symtable.h - tabulka symbolů (rozhraní)
 * Autor:   Mariana Akhmetshina (xakhmem00)
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>

/* datove typy jazyka IFJ26 */
typedef enum {
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_UNIT,
    TYPE_BOOLEAN,
    TYPE_UNKNOWN
} DataType;

/* druh symbolu */
typedef enum {
    SYM_VARIABLE,
    SYM_FUNCTION
} SymbolKind;

#endif