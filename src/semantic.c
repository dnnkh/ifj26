/*
 * Soubor: Sémantická analýza 
 * Autor:   Mariana Akhmetshina (xakhmem00)
 */

#include "semantic.h"
#include "parser.h"    
#include "symtable.h"  
#include <stdbool.h>

/* je typ číselný */
static bool is_numeric(DataType t)
{
    return t == Type_Int || t == Type_Double;
}

/* vrátí typ výsledku binární operace nebo Type_Unknown při chybě 6 */
static DataType sem_binary_type(TokenType op, DataType left, DataType right)
{
    if (left == Type_Boolean || right == Type_Boolean) {
        return Type_Unknown;
    }

    switch (op) {
        case TT_OP_Plus:
            if (is_numeric(left) && is_numeric(right)) {
                if (left == Type_Int && right == Type_Int) {
                    return Type_Int;
                }
                return Type_Double;
            }
            if (left == Type_String && right == Type_String) {
                return Type_String;
            }
            return Type_Unknown;

        case TT_OP_Minus:
        case TT_OP_Star:
        case TT_OP_Backslash:
            if (is_numeric(left) && is_numeric(right)) {
                if (left == Type_Int && right == Type_Int) {
                    return Type_Int;
                }
                return Type_Double;
            }
            return Type_Unknown;

        case TT_OP_Lower:
        case TT_OP_LowerEqual:
        case TT_OP_Greater:
        case TT_OP_GreaterEqual:
            if ((is_numeric(left) && is_numeric(right)) ||
                (left == Type_String && right == Type_String)) {
                return Type_Boolean;
            }
            return Type_Unknown;

        case TT_OP_Equal:
        case TT_OP_NotEqual:
            if ((is_numeric(left) && is_numeric(right)) || left == right) {
                return Type_Boolean;
            }
            return Type_Unknown;

        default:
            return Type_Unknown;
    }
}

/* Vrátí typ výsledku unární operace nebo Type_Unknown při chybě 6 */
static DataType sem_unary_type(DataType operand)
{
    if (is_numeric(operand)) {
        return operand;
    }
    return Type_Unknown;
}