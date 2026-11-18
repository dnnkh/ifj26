/*
 * Autor: Oleg Semenov (x239664)
 */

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

/* Akce v precedenční tabulce */
typedef enum {
    PREC_SHIFT,
    PREC_REDUCE,
    PREC_EQUAL,
    PREC_ERROR,
    PREC_OK
} PrecAction;

/* Precedenční tabulka */
static const PrecAction prec_table[9][9] = {
    {PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT},
    {PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT},
    {PREC_SHIFT, PREC_SHIFT, PREC_ERROR, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT},
    {PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERROR, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT},
    {PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_EQUAL, PREC_SHIFT, PREC_ERROR, PREC_SHIFT},
    {PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_ERROR, PREC_REDUCE, PREC_ERROR, PREC_REDUCE, PREC_ERROR},
    {PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_ERROR, PREC_REDUCE, PREC_ERROR, PREC_REDUCE, PREC_ERROR},
    {PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERROR, PREC_SHIFT, PREC_OK, PREC_SHIFT},
    {PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT}
};

/* Převede token na symbol tabulky */
static PrecSymbol get_symbol(Token token, bool expect_operand)
{
    switch (token.type)
    {
        case TT_OP_Star:
        case TT_OP_Backslash:
            return PREC_MUL_DIV;

        case TT_OP_Plus:
            return PREC_ADD_SUB;

        case TT_OP_Minus:
            return expect_operand ? PREC_UNARY_MINUS : PREC_ADD_SUB;

        case TT_OP_Lower:
        case TT_OP_LowerEqual:
        case TT_OP_Greater:
        case TT_OP_GreaterEqual:
            return PREC_REL;

        case TT_OP_Equal:
        case TT_OP_NotEqual:
            return PREC_EQ;

        case TT_LeftParenthesis:
            return PREC_LPAREN;

        case TT_RightParenthesis:
            return PREC_RPAREN;

        case TT_L_Int:
        case TT_L_Double:
        case TT_L_String:
        case TT_L_Unit:
        case TT_Identifier:
            return PREC_OPERAND;

        default:
            return PREC_END;
    }
}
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

typedef struct {
    PrecItem items[PREC_STACK_MAX];
    int top; // Počet prvků = index prvního volného místa
} PrecStack;


static void stack_init(PrecStack *s)
{
    s->top = 0;
    PrecItem item = {0};
    item.type = ITEM_TERMINAL;
    item.symbol = PREC_END;
    s->items[s->top++] = item;
}

static bool stack_push(PrecStack *s, PrecItem item)
{
    if (s->top >= PREC_STACK_MAX)
        return false;

    s->items[s->top++] = item;
    return true;
}

static PrecItem *stack_top_terminal(PrecStack *s)
{
    for (int i = s->top - 1; i >= 0; i--)
    {
        if (s->items[i].type == ITEM_TERMINAL)
            return &s->items[i];
    }

    return NULL;
}

static bool stack_insert_marker(PrecStack *s)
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
