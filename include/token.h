/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  token.h - tokeny lexikálního analyzátoru (rozhraní)
 * Autor:   Daniel Nos (xnosda00)
 */

#ifndef _TOKEN_H_
#define _TOKEN_H_

#include "dString.h"

typedef enum {
    TT_EndOfFile = 1,
    TT_Error,

    TT_Newline,
    TT_Indent,
    TT_UnIndent,

    TT_Identifier,

    TT_Tag,

    TT_Colon,
    TT_Dot,
    TT_LeftParenthesis,
    TT_RightParenthesis,
    TT_Comma,
    TT_Semicolon,
    TT_ExclamationMark,
    TT_Assign,

    TT_OP_Minus,
    TT_OP_Plus,
    TT_OP_Lower,
    TT_OP_Greater,
    TT_OP_LowerEqual,
    TT_OP_GreaterEqual,
    TT_OP_Star,
    TT_OP_Backslash,
    TT_OP_Equal,
    TT_OP_NotEqual,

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

extern const char *TokenTypeToString[];

typedef struct {
    TokenType type;
    String *value;
    size_t row;
    size_t column;
} Token;

#endif
