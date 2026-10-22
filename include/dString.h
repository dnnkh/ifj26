#ifndef _DSTRING_H_
#define _DSTRING_H_

#include <stddef.h>
#include <stdbool.h>

typedef struct {
    char *characters;
    size_t length;
    size_t capacity;
} String;

// Allocates new string. Returns NULL on failed malloc.
String* string_new(size_t capacity);
void string_free(String *string);
bool string_appendChar(String *string, char ch);
void string_clear(String *string);
// Allocates a copy of string. Returns NULL on failed malloc.
String* string_copy(String *string);
void string_print(String *string);

#endif
