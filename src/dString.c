/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  dString.c - dynamický řetězec
 * Autor:   Daniel Nos (xnosda00)
 */

#include "dString.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MIN_CAPACITY 1

String* string_new(size_t capacity)
{
    String* string = malloc(sizeof(String));
    if (!string) {
        return NULL;
    }

    string->capacity = capacity > MIN_CAPACITY ? capacity : MIN_CAPACITY;
    string->length = 0;

    string->string = malloc(string->capacity + 1);
    if (!string->string) {
        free(string);
        return NULL;
    }

    string->string[0] = '\0';

    return string;
}

void string_clear(String* string)
{
    assert(string != NULL);

    string->length = 0;
    string->string[0] = '\0';
}

void string_free(String* string)
{
    assert(string != NULL);

    free(string->string);
    free(string);
}

bool string_appendChar(String* string, char character)
{
    assert(string != NULL);

    if (string->length >= string->capacity) {
        if (string->capacity > SIZE_MAX / 2) {
            return false;
        }

        size_t newCapacity = string->capacity * 2;

        char* newCharacters = realloc(string->string, newCapacity + 1);
        if (!newCharacters) {
            return false;
        }

        string->string = newCharacters;
        string->capacity = newCapacity;
    }

    string->string[string->length] = character;
    string->length++;

    string->string[string->length] = '\0';

    return true;
}

String* string_copy(String* string)
{
    assert(string != NULL);

    String* copy = string_new(string->length);
    if (!copy) {
        return NULL;
    }

    memcpy(copy->string, string->string, string->length);
    copy->length = string->length;
    copy->string[copy->length] = '\0';

    return copy;
}

bool string_compare(String* string, char* cString)
{
    assert(string != NULL);
    assert(cString != NULL);

    return strcmp(string->string, cString) == 0;
}
