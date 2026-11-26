/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  dString.h - dynamický řetězec (rozhraní)
 * Autor:   Daniel Nos (xnosda00)
 */

#ifndef _DSTRING_H_
#define _DSTRING_H_

#include <stddef.h>
#include <stdbool.h>

typedef struct {
    char *string;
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
bool string_compare(String *string, char *cString);

#endif
