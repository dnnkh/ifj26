/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  dArray.c - dynamické pole
 * Autor:   Daniel Nos (xnosda00)
 */

#include "dArray.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

#define MIN_CAPACITY 1

Array *array_new(size_t capacity) {

    Array *array = malloc(sizeof(Array));
    if (!array) {
        return NULL;
    }

    array->capacity = capacity;
    if (capacity < MIN_CAPACITY) {
        array->capacity = MIN_CAPACITY;
    }

    if (array->capacity > SIZE_MAX / sizeof(void *)) {
        free(array);
        return NULL;
    }

    array->length = 0;
    array->items = malloc(array->capacity * sizeof(void*));

    if (!array->items) {
        free(array);
        return NULL;
    }

    return array;
}

void array_free(Array *array, void (*freeFunction)(void *)) {
    assert(array != NULL);

    if (freeFunction != NULL) {
        for (size_t i = 0; i < array->length; i++) {
            freeFunction(array->items[i]);
        }
    }

    free(array->items);
    free(array);
}

bool array_append(Array *array, void *item) {
    assert(array != NULL);

    if (array->length >= array->capacity) {
        if (array->capacity > SIZE_MAX / 2) {
            return false;
        }

        size_t newCapacity = array->capacity * 2;
        if (newCapacity > SIZE_MAX / sizeof(*array->items)) {
            return false;
        }

        void **items = realloc(array->items, newCapacity * sizeof(*items));
        if (!items) {
            return false;
        }

        array->items = items;
        array->capacity = newCapacity;
    }

    array->items[array->length++] = item;
    return true;
}

bool array_set(Array *array, size_t index, void *item) {
    assert(array != NULL);

    if (index >= array->length) {
        return false;
    }

    array->items[index] = item;
    return true;
}

void *array_get(const Array *array, size_t index) {
    assert(array != NULL);

    if (index >= array->length) {
        return NULL;
    }

    return array->items[index];
}

void *array_pop(Array *array) {
    assert(array != NULL);

    if (array->length == 0) {
        return NULL;
    }

    array->length--;
    return array->items[array->length];
}

void array_clear(Array *array, void (*freeFunction)(void *)) {
    assert(array != NULL);

    if (freeFunction != NULL) {
        for (size_t i = 0; i < array->length; i++) {
            freeFunction(array->items[i]);
        }
    }

    array->length = 0;
}

size_t array_length(const Array *array) {
    assert(array != NULL);

    return array->length;
}
