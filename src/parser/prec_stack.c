/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  prec_stack.c - zásobník pro precedenční syntaktickou analýzu
 * Autor:   Oleg Semenov (x239664)
 */

#include "prec_stack.h"

void stack_init(PrecStack *s)
{
    s->top = 0;
    PrecItem item = {0};
    item.type = ITEM_TERMINAL;
    item.symbol = PREC_END;
    s->items[s->top++] = item;
}

bool stack_push(PrecStack *s, PrecItem item)
{
    if (s->top >= PREC_STACK_MAX)
        return false;

    s->items[s->top++] = item;
    return true;
}

/* [AI] s asistencí ChatGPT, prompt: "Jak najít nejvyšší terminál na zásobníku PSA
 * a vložit za něj zarážku '<'"
 * Týká se funkcí stack_top_terminal a stack_insert_marker, zbytek zásobníku je vlastní. */

PrecItem *stack_top_terminal(PrecStack *s)
{
    for (int i = s->top - 1; i >= 0; i--)
    {
        if (s->items[i].type == ITEM_TERMINAL)
            return &s->items[i];
    }

    return NULL;
}

bool stack_insert_marker(PrecStack *s)
{
    if (s->top >= PREC_STACK_MAX) {
        return false;
    }
    int pos = s->top - 1;
    while (pos >= 0 && s->items[pos].type != ITEM_TERMINAL)
        pos--;
    if (pos < 0) {
        return false;
    }

    pos++;
    for (int i = s->top; i > pos; i--)
        s->items[i] = s->items[i - 1];
    PrecItem marker = {0};
    marker.type = ITEM_MARKER;
    s->items[pos] = marker;
    s->top++;

    return true;
}

void stack_free(PrecStack *s)
{
    for (int i = 0; i < s->top; i++) {
        if (s->items[i].type == ITEM_NONTERMINAL) {
            node_free(s->items[i].node);
        } else if (s->items[i].type == ITEM_TERMINAL &&
            s->items[i].token.value != NULL) {
            string_free(s->items[i].token.value);
        }
    }
    s->top = 0;
}
