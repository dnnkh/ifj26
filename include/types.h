/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  types.h - datové typy jazyka IFJ26 (sdílené parserem i tabulkou symbolů)
 * Autor:   Mariana Akhmetshina (xakhmem00)
 */

#ifndef TYPES_H
#define TYPES_H

/* datové typy jazyka IFJ26 */
typedef enum {
    Type_Int,
    Type_Double,
    Type_String,
    Type_Unit,
    Type_Boolean,
    Type_Unknown,
    Type_Any
} DataType;

#endif
