#ifndef _SYMTABLE_H_
#define _SYMTABLE_H_

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char *key;
    void *value;
} Slot;

typedef struct {
    Slot *slots;
    size_t capacity;
    size_t size;
} SymTable;

SymTable *symtable_new();
void symtable_free(SymTable *table);
bool symtable_insert(SymTable *table, const char *key, void *value);
void *symtable_get(SymTable *table, char *key);

#endif
