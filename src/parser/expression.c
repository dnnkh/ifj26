/*
 * Autor: Oleg Semenov (x239664)
 */

#include <stdbool.h>
#include "parser_internal.h"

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
