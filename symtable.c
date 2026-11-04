/*
 * Projekt: IFJ26
 * Soubor:  symtable.c - tabulka symbolů (TRP s implicitním zřetězením)
 * Autor:   Mariana Akhmetshina (xakhmem00)
 */

#include "symtable.h"
#define SYMTABLE_SIZE 101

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
    int param_count; 
    DataType *param_types;
} Cell;

struct symtable { 
    Cell cells[SYMTABLE_SIZE];
    int cell_count;
};

/* Hashovaci f-ce DJB - prevzato z: IAL, 
prednaska Vyhledavaci tabulky III, slajd 13 */
static unsigned long symtable_hash(const char *key)
{
  unsigned long hash = 5381;
  int c;
  while ((c = *key++))
    hash = ((hash << 5) + hash) + (unsigned char)c;
  return hash % SYMTABLE_SIZE;
}