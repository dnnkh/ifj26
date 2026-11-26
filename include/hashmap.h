/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  hashmap.h - hashovací tabulka klíčových slov (rozhraní)
 * Autor:   Daniel Nos (xnosda00)
 */

#ifndef _HASHMAP_H_
#define _HASHMAP_H_

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char* key;
    void* value;
} Slot;

typedef struct {
    Slot* slots;
    size_t capacity;
    size_t size;
} HashMap;

HashMap* hashmap_new(void);
void hashmap_free(HashMap* table);
bool hashmap_insert(HashMap* table, const char* key, void* value);
void* hashmap_get(HashMap* table, char* key);

#endif
