#ifndef _TOKEN_H_
#define _TOKEN_H_

#include "dString.h"

typedef enum {
    TT_EndOfFile,

    TT_Identifier,

    TT_D_Colon,
    TT_D_Dot,
    TT_D_LeftParenthesis,
    TT_D_RightParenthesis,

    TT_OP_Minus,
    TT_OP_Plus,
    TT_OP_Lower,
    TT_OP_Greater,
    TT_OP_Star,
    TT_OP_Equals,

    TT_L_Int,
    TT_L_Double,
    TT_L_String,
    TT_L_Unit,

    TT_K_def,
    TT_K_do,
    TT_K_Double,
    TT_K_else,
    TT_K_if,
    TT_K_import,
    TT_K_Int,
    TT_K_return,
    TT_K_String,
    TT_K_then,
    TT_K_Unit,
    TT_K_val,
    TT_K_var,
    TT_K_while,
    TT_K_Boolean,
    TT_K_case,
    TT_K_class,
    TT_K_extension,
    TT_K_for,
    TT_K_List,
    TT_K_match,
    TT_K_type,
} TokenType;

typedef struct {
    TokenType type;
    String *value;
} Token;

#endif
