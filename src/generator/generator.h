/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  generator.h - generátor cílového kódu IFJcode26 (rozhraní)
 * Autor:   David Tomšů (xtomsud00)
 */

#ifndef _GENERATOR_H_
#define _GENERATOR_H_

#include "parser.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum
{
    LBL_NONE,
    LBL_IF_THEN_END,
    LBL_IF_ELSE_END,
    LBL_WHILE_END,
    LBL_FOR_END,
    LBL_MATCH_END
} LabelKind;

/* struktura pro uložení návěští */
typedef struct
{
    LabelKind kind;
    int id;
} Label;

/* zásobník pro návěští, převzato z 5. přednášky IAL */
typedef struct tdata
{
    Label label;
} TData;

typedef struct tselem
{
    TData data;
    struct tselem *next;
} TSElem;

typedef struct tstack
{
    TSElem *top;
} TStack;

void InitStack(TStack *s);
bool IsEmpty(const TStack *s);
bool Push(TStack *s, TData d);
void Pop(TStack *s);
TData *TopPtr(TStack *s);
void DisposeStack(TStack *s);

bool generateCode(Program *program);

#endif
