/*
 * Soubor:  Sémantická analýza 
 * Autor:   Mariana Akhmetshina (xakhmem00)
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H
#include "parser.h"

/* provede sémantickou analýzu programu, vrátí kód chyby (OK = 0) */
int semantic_check(Program *program);
#endif
