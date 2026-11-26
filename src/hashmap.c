/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  hashmap.c - hashovací tabulka klíčových slov lexikálního analyzátoru
 * Autor:   Daniel Nos (xnosda00)
 */

#include "hashmap.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define START_CAPACITY 16

static Slot* allocateSlots(HashMap* table, size_t capacity)
{
    assert(table != NULL);

    Slot* slots = malloc(capacity * sizeof(Slot));
    if (!slots) {
        free(slots);
        return NULL;
    }

    for (size_t i = 0; i < capacity; i++) {
        slots[i].key = NULL;
        slots[i].value = NULL;
    }

    return slots;
}

static size_t hash(const char* key)
{
    assert(key != NULL);
    size_t hash = 0;

    for (size_t i = 0; key[i] != '\0'; i++) {
        hash = hash * 131 + (unsigned char)key[i];
    }

    return hash;
}

static bool findSlot(HashMap* table, const char* key, size_t* index)
{
    assert(table != NULL);
    size_t i = hash(key) % table->capacity;

    while (table->slots[i].key != NULL) {
        if (strcmp(table->slots[i].key, key) == 0) {
            *index = i;
            return true;
        }

        i++;
        i = i % table->capacity;
    }

    *index = i;
    return false;
}

static bool grow(HashMap* table)
{
    assert(table != NULL);

    if (table->capacity > SIZE_MAX / 2) {
        return false;
    }

    size_t newCapacity = table->capacity * 2;
    Slot* newSlots = allocateSlots(table, newCapacity);
    if (!newSlots) {
        return false;
    }

    // Move slots
    for (size_t i = 0; i < table->capacity; i++) {
        if (table->slots[i].key != NULL) {
            size_t index = hash(table->slots[i].key) % newCapacity;

            while (newSlots[index].key != NULL) {
                index = (index + 1) % newCapacity;
            }

            newSlots[index].key = table->slots[i].key;
            newSlots[index].value = table->slots[i].value;
        }
    }

    free(table->slots);
    table->slots = newSlots;
    table->capacity = newCapacity;

    return true;
}

HashMap* hashmap_new(void)
{
    HashMap* table = malloc(sizeof(HashMap));
    if (!table) {
        return NULL;
    }

    table->capacity = START_CAPACITY;
    table->size = 0;

    table->slots = allocateSlots(table, table->capacity);
    if (!table->slots) {
        free(table);
        return NULL;
    }

    return table;
}

void hashmap_free(HashMap* table)
{
    assert(table != NULL);

    for (size_t i = 0; i < table->capacity; i++) {
        free(table->slots[i].key);
    }

    free(table->slots);
    free(table);
}

bool hashmap_insert(HashMap* table, const char* key, void* value)
{
    assert(table != NULL);
    assert(key != NULL);

    if ((double)table->size / (double)table->capacity >= 0.75) {
        if (!grow(table)) {
            return false;
        }
    }

    // Find slot
    size_t index;
    bool keyExists = findSlot(table, key, &index);

    if (keyExists) {
        table->slots[index].value = value;
        return true;
    }

    // Copy key
    size_t length = strlen(key) + 1;
    char* keyCopy = malloc(length);
    if (!keyCopy) {
        return false;
    }
    memcpy(keyCopy, key, length);

    table->slots[index].key = keyCopy;
    table->slots[index].value = value;
    table->size++;

    return true;
}

void* hashmap_get(HashMap* table, char* key)
{
    assert(table != NULL);
    assert(key != NULL);

    size_t index;
    if (findSlot(table, key, &index)) {
        return table->slots[index].value;
    }

    return NULL;
}
