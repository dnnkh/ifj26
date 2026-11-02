/*
 * Projekt: IFJ26
 * Soubor:  symtable.c - tabulka symbolů (TRP s implicitním zřetězením)
 * Autor:   Mariana Akhmetshina (xakhmem00)
 */

#include "symtable.h"

/* stav bunky tabulky */
typedef enum {
    CELL_EMPTY,
    CELL_USED,
    CELL_DELETED
} CellState;

/* jedna bunka tabulky */
typedef struct {
    char *key;
    CellState state;
    DataType type;
    SymbolKind kind;
    bool modifiable;
} Cell;