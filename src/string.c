#include "dString.h"

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>

#define MIN_CAPACITY 1

String* string_new(size_t capacity) {
    assert(capacity >= 0);

    String *string = malloc(sizeof(String));
    if (!string) {
        return NULL;
    }

    string->capacity = capacity > MIN_CAPACITY ? capacity : MIN_CAPACITY;
    string->length = 0;

    string->characters = malloc(string->capacity);
    if (!string->characters) {
        free(string);
        return NULL;
    }

    return string;
}

void string_free(String *string) {
    assert(string != NULL);

    free(string->characters);
    free(string);
}

bool string_appendChar(String *string, char character) {
    assert(string != NULL);

    if (string->length >= string->capacity) {
        size_t newCapacity = string->capacity * 2;

        char *newCharacters = realloc(string->characters, newCapacity);
        if (!newCharacters) {
            return false;
        }
        
        string->characters = newCharacters;
        string->capacity = newCapacity;
    }
    
    string->characters[string->length] = character;
    string->length++;

    return true;
}
