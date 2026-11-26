/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  prec_stack.h - zásobník pro precedenční syntaktickou analýzu (rozhraní)
 * Autor:   Oleg Semenov (x239664)
 */

#ifndef PREC_STACK_H
#define PREC_STACK_H
#include <stdbool.h>
#include "parser_internal.h"
#define PREC_STACK_MAX 256

/* Symboly precedenční tabulky */
typedef enum {
    PREC_MUL_DIV = 0,
    PREC_ADD_SUB,
    PREC_REL,
    PREC_EQ,
    PREC_LPAREN,
    PREC_RPAREN,
    PREC_OPERAND,
    PREC_END,
    PREC_UNARY_MINUS
} PrecSymbol;

/* Druh prvku na zásobníku PSA */
typedef enum {
    ITEM_TERMINAL,
    ITEM_NONTERMINAL,
    ITEM_MARKER
} PrecItemType;

/* Prvek zásobníku PSA */
typedef struct {
    PrecItemType type;
    PrecSymbol symbol;
    Token token;
    Node *node;
} PrecItem;

/* Zásobník PSA */
typedef struct {
    PrecItem items[PREC_STACK_MAX];
    int top; // index prvního volného místa
} PrecStack;

/* Inicializuje zásobník a vloží na dno symbol $ */
void stack_init(PrecStack *s);

/* Vloží prvek na vrchol */
bool stack_push(PrecStack *s, PrecItem item);

/* Vrací nejvyšší terminál na zásobníku */
PrecItem *stack_top_terminal(PrecStack *s);

/* Vloží zarážku < hned za nejvyšší terminál */
bool stack_insert_marker(PrecStack *s);

/* Uvolní všechny prvky zásobníku */
void stack_free(PrecStack *s);

#endif
