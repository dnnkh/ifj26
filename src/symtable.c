/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  symtable.c - tabulka symbolů (TRP s implicitním zřetězením)
 * Autor:   Mariana Akhmetshina (xakhmem00)
 */

#include "symtable.h"
#include <stdlib.h>
#include <string.h>
#define SYMTABLE_SIZE 101
#define SCOPE_MAX 64

/* stav bunky tabulky */
typedef enum {
    CELL_EMPTY,
    CELL_USED,
    CELL_DELETED
} CellState;

/* jedna bunka tabulky */
typedef struct {
    char* key;
    CellState state;
    SymbolData data;
} Cell;

struct symtable {
    Cell cells[SYMTABLE_SIZE];
    int cell_count;
};

/* Hashovaci f-ce DJB - prevzato z: IAL,
prednaska Vyhledavaci tabulky III, slajd 13 */
static unsigned long symtable_hash(const char* key)
{
    unsigned long hash = 5381;
    int c;
    while ((c = *key++))
        hash = ((hash << 5) + hash) + (unsigned char)c;
    return hash % SYMTABLE_SIZE;
}

Symtable* symtable_create(void)
{
    Symtable* tabel = malloc(sizeof(Symtable));
    if (tabel == NULL) {
        return NULL;
    }
    for (int i = 0; i < SYMTABLE_SIZE; i++) {
        tabel->cells[i].key = NULL;
        tabel->cells[i].state = CELL_EMPTY;
        tabel->cells[i].data.param_types = NULL;
    }
    tabel->cell_count = 0;
    return tabel;
}

SymbolData* symtable_search(Symtable* t, const char* key)
{
    unsigned long index = symtable_hash(key);

    for (int i = 0; i < SYMTABLE_SIZE; i++) {
        if (t->cells[index].state == CELL_EMPTY) {
            return NULL;
        }
        if (t->cells[index].state == CELL_USED
            && strcmp(t->cells[index].key, key) == 0) {
            return &t->cells[index].data;
        }
        index = (index + 1) % SYMTABLE_SIZE;
    }
    return NULL;
}

bool symtable_insert(Symtable* t, const char* key, SymbolData data)
{
    if (symtable_search(t, key) != NULL) {
        return false;
    }
    if (t->cell_count == SYMTABLE_SIZE - 1) {
        return false;
    }
    unsigned long index = symtable_hash(key);
    for (int i = 0; i < SYMTABLE_SIZE; i++) {
        if (t->cells[index].state != CELL_USED) {
            char* copy = malloc(strlen(key) + 1);
            if (copy == NULL) {
                return false;
            }
            strcpy(copy, key);
            t->cells[index].key = copy;
            t->cells[index].data = data;
            t->cells[index].state = CELL_USED;
            t->cell_count++;
            return true;
        }
        index = (index + 1) % SYMTABLE_SIZE;
    }
    return false;
}

bool symtable_delete(Symtable* t, const char* key)
{
    unsigned long index = symtable_hash(key);

    for (int i = 0; i < SYMTABLE_SIZE; i++) {
        if (t->cells[index].state == CELL_EMPTY) {
            return false;
        }
        if (t->cells[index].state == CELL_USED && strcmp(t->cells[index].key, key) == 0) {
            free(t->cells[index].key);
            free(t->cells[index].data.param_types);
            t->cells[index].key = NULL;
            t->cells[index].data.param_types = NULL;
            t->cells[index].state = CELL_DELETED;
            t->cell_count--;
            return true;
        }
        index = (index + 1) % SYMTABLE_SIZE;
    }
    return false;
}

void symtable_free(Symtable* t)
{
    for (int i = 0; i < SYMTABLE_SIZE; i++) {
        free(t->cells[i].key);
        free(t->cells[i].data.param_types);
    }
    free(t);
}

struct scope_stack {
    Symtable* tables[SCOPE_MAX];
    int count;
};

ScopeStack* scope_create(void)
{
    ScopeStack* stack = malloc(sizeof(ScopeStack));
    if (stack == NULL) {
        return NULL;
    }
    stack->count = 0;
    return stack;
}

bool scope_push(ScopeStack* s)
{
    if (s->count == SCOPE_MAX) {
        return false;
    }
    Symtable* t = symtable_create();
    if (t == NULL) {
        return false;
    }
    s->tables[s->count] = t;
    s->count++;
    return true;
}

void scope_pop(ScopeStack* s)
{
    if (s->count == 0) {
        return;
    }
    s->count--;
    symtable_free(s->tables[s->count]);
}

bool scope_insert(ScopeStack* s, const char* key, SymbolData data)
{
    if (s->count == 0) {
        return false;
    }
    return symtable_insert(s->tables[s->count - 1], key, data);
}

SymbolData* scope_lookup(ScopeStack* s, const char* key)
{
    for (int i = s->count - 1; i >= 0; i--) {
        SymbolData* found = symtable_search(s->tables[i], key);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

void scope_free(ScopeStack* s)
{
    while (s->count > 0) {
        scope_pop(s);
    }
    free(s);
}

static bool add_builtin(Symtable* t, const char* name, DataType ret,
    int count, DataType p1, DataType p2, DataType p3)
{
    SymbolData data;
    data.kind = SYM_FUNCTION;
    data.type = ret;
    data.modifiable = false;
    data.param_count = count;
    data.param_types = NULL;

    if (count > 0) {
        data.param_types = malloc(count * sizeof(DataType));
        if (data.param_types == NULL) {
            return false;
        }
        DataType all[3] = { p1, p2, p3 };
        for (int i = 0; i < count; i++) {
            data.param_types[i] = all[i];
        }
    }

    if (!symtable_insert(t, name, data)) {
        free(data.param_types);
        return false;
    }
    return true;
}

/* vlozi do tabulky vsechny vestavene funkce IFJ26 */
bool symtable_add_builtins(Symtable* t)
{
    if (!add_builtin(t, "subStr", Type_String, 3, Type_String, Type_Int, Type_Int))
        return false;
    if (!add_builtin(t, "readInt", Type_Int, 0, Type_Unknown, Type_Unknown, Type_Unknown))
        return false;
    if (!add_builtin(t, "print", Type_Unit, 1, Type_Any, Type_Unknown, Type_Unknown))
        return false;
    if (!add_builtin(t, "readLine", Type_String, 0, Type_Unknown, Type_Unknown, Type_Unknown))
        return false;
    if (!add_builtin(t, "readDouble", Type_Double, 0, Type_Unknown, Type_Unknown, Type_Unknown))
        return false;
    if (!add_builtin(t, "toStr", Type_String, 1, Type_Any, Type_Unknown, Type_Unknown))
        return false;
    if (!add_builtin(t, "toInt", Type_Int, 1, Type_Double, Type_Unknown, Type_Unknown))
        return false;
    if (!add_builtin(t, "strLength", Type_Int, 1, Type_String, Type_Unknown, Type_Unknown))
        return false;
    if (!add_builtin(t, "ord", Type_Int, 2, Type_String, Type_Int, Type_Unknown))
        return false;
    if (!add_builtin(t, "chr", Type_String, 1, Type_Int, Type_Unknown, Type_Unknown))
        return false;
    return true;
}
