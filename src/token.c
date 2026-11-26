/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  token.c - tokeny lexikálního analyzátoru
 * Autor:   Daniel Nos (xnosda00)
 */

#include "token.h"

const char* TokenTypeToString[] = {
    [TT_EndOfFile] = "EndOfFile",
    [TT_Error] = "Error",

    [TT_Newline] = "Newline",
    [TT_Indent] = "Indent",
    [TT_UnIndent] = "Dedent",

    [TT_Identifier] = "Identifier",

    [TT_Tag] = "Tag",

    [TT_Colon] = "Colon",
    [TT_Dot] = "Dot",
    [TT_LeftParenthesis] = "LeftParenthesis",
    [TT_RightParenthesis] = "RightParenthesis",
    [TT_Comma] = "Comma",
    [TT_Semicolon] = "Semicolon",
    [TT_ExclamationMark] = "ExclamationMark",
    [TT_Assign] = "Assign",

    [TT_OP_Minus] = "OP_Minus",
    [TT_OP_Plus] = "OP_Plus",
    [TT_OP_Lower] = "OP_Lower",
    [TT_OP_Greater] = "OP_Greater",
    [TT_OP_LowerEqual] = "OP_LowerEqual",
    [TT_OP_GreaterEqual] = "OP_GreaterEqual",
    [TT_OP_Star] = "OP_Star",
    [TT_OP_Backslash] = "OP_Backslash",
    [TT_OP_Equal] = "OP_Equal",
    [TT_OP_NotEqual] = "OP_NotEqual",

    [TT_L_Int] = "L_Int",
    [TT_L_Double] = "L_Double",
    [TT_L_String] = "L_String",
    [TT_L_Unit] = "L_Unit",

    [TT_K_def] = "K_def",
    [TT_K_do] = "K_do",
    [TT_K_Double] = "K_Double",
    [TT_K_else] = "K_else",
    [TT_K_if] = "K_if",
    [TT_K_import] = "K_import",
    [TT_K_Int] = "K_Int",
    [TT_K_return] = "K_return",
    [TT_K_String] = "K_String",
    [TT_K_then] = "K_then",
    [TT_K_Unit] = "K_Unit",
    [TT_K_val] = "K_val",
    [TT_K_var] = "K_var",
    [TT_K_while] = "K_while",
    [TT_K_Boolean] = "K_Boolean",
    [TT_K_case] = "K_case",
    [TT_K_class] = "K_class",
    [TT_K_extension] = "K_extension",
    [TT_K_for] = "K_for",
    [TT_K_List] = "K_List",
    [TT_K_match] = "K_match",
    [TT_K_type] = "K_type",
};
