/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  dArray.h - dynamické pole (rozhraní)
 * Autor:   Daniel Nos (xnosda00)
 */

#ifndef _ARRAY_H_
#define _ARRAY_H_

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    void **items;
    size_t length;
    size_t capacity;
} Array;

// Allocates a new array. Returns NULL on failed malloc.
Array *array_new(size_t capacity);
// Frees the array. If freeFunction is not NULL, it is called for every stored item.
void array_free(Array *array, void (*freeFunction)(void *));

bool array_append(Array *array, void *item);
bool array_set(Array *array, size_t index, void *item);
void *array_get(const Array *array, size_t index);
void *array_pop(Array *array);
void array_clear(Array *array, void (*freeFunction)(void *));
size_t array_length(const Array *array);

#endif
