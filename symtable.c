/*
 * Projekt: IFJ26
 * Soubor:  symtable.c - tabulka symbolů (TRP s implicitním zřetězením)
 * Autor:   Mariana Akhmetshina (xakhmem00)
 */
#include <stdlib.h>
#include "symtable.h"
#include <string.h>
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
    SymbolData data;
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

Symtable *symtable_create(void)
{
    Symtable *tabel = malloc(sizeof(Symtable));
    if (tabel == NULL) {
        return NULL;
    }
    for (int i = 0; i < SYMTABLE_SIZE; i++) {
        tabel->cells[i].key = NULL;
        tabel->cells[i].state = CELL_EMPTY;   
    }
    tabel->cell_count = 0;
    return tabel;                          
}

SymbolData *symtable_search(Symtable *t, const char *key)
{
    unsigned long index = symtable_hash(key);

    for (int i = 0; i < SYMTABLE_SIZE; i++) {
        if ( t->cells[index].state == CELL_EMPTY) {
            return NULL;
        }
        if ( t->cells[index].state == CELL_USED
 && strcmp(t->cells[index].key, key) == 0) {
            return &t->cells[index].data;
        }
        index = (index + 1) % SYMTABLE_SIZE;
    }
    return NULL;
}