#include "dString.h"

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define MIN_CAPACITY 1

String* string_new(size_t capacity) {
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

void string_clear(String *string) {
    assert(string != NULL);

    string->length = 0;
}

void string_free(String *string) {
    assert(string != NULL);

    free(string->characters);
    free(string);
}

bool string_appendChar(String *string, char character) {
    assert(string != NULL);

    if (string->length >= string->capacity) {
        if (string->capacity > SIZE_MAX / 2) {
            return false;
        }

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

String* string_copy(String *string) {
    assert(string != NULL);

    String *copy = string_new(string->length);
    if (!copy) {
        return NULL;
    }

    memcpy(copy->characters, string->characters, string->length);
    copy->length = string->length;

    return copy;
}

void string_print(String *string) {
    fwrite(string->characters, sizeof(char), string->length, stdout);
}
