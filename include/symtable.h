/*
 * Projekt: IFJ26
 * Soubor:  symtable.h - tabulka symbolů (rozhraní)
 * Autor:   Mariana Akhmetshina (xakhmem00)
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>

/* datove typy jazyka IFJ26 */
typedef enum {
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_UNIT,
    TYPE_BOOLEAN,
    TYPE_UNKNOWN,
    TYPE_ANY
} DataType;

/* druh symbolu */
typedef enum {
    SYM_VARIABLE,
    SYM_FUNCTION
} SymbolKind;

/* informace o symbolu */ 
typedef struct {
 DataType type;
    SymbolKind kind;
    bool modifiable;
    int param_count; 
    DataType *param_types;
 } SymbolData;

 /* tabulka symbolu */
typedef struct symtable Symtable;

/* vytvori novou prazdnou tabulku, vraci NULL pri chybe */
Symtable *symtable_create(void);

/* vyhleda symbol podle jmena */
SymbolData *symtable_search(Symtable *t, const char *key);

/* vlozi novy symbol. 
vraci false pokud uz existuje nebo neni misto/pamet */
bool symtable_insert(Symtable *t, const char *key, SymbolData data);

/* odstrani symbol */
bool symtable_delete(Symtable *t, const char *key);

/* uvolni celou tabulku vcetne vsech jmen */
void symtable_free(Symtable *t);

typedef struct scope_stack ScopeStack;

/* vytvori prazdny zasobnik rozsahu platnosti */
ScopeStack *scope_create(void);

/* vstup do noveho bloku: 
prida tabulku na vrchol */
bool scope_push(ScopeStack *s);

/* vystup z bloku: 
odstrani a uvolni tabulku na vrcholu */
void scope_pop(ScopeStack *s);

/*  vlozi symbol do aktualniho bloku */
bool scope_insert(ScopeStack *s, const char *key, SymbolData data);

/* vyhleda symbol od nejvnitrnejsiho bloku k vnejsimu */
SymbolData *scope_lookup(ScopeStack *s, const char *key);

/* uvolni cely zasobnik vcetne vsech tabulek */
void scope_free(ScopeStack *s);

/* vlozi do tabulky vsechny vestavene funkce IFJ26 */
bool symtable_add_builtins(Symtable *t);

#endif
