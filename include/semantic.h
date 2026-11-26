/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  semantic.h - sémantická analýza (rozhraní)
 * Autor:   Mariana Akhmetshina (xakhmem00)
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H
#include "parser.h"

/* provede sémantickou analýzu programu, vrátí kód chyby (OK = 0) */
int semantic_check(Program* program);
#endif
