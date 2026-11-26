/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  parser.h - syntaktický analyzátor a uzly AST (rozhraní)
 * Autor:   Daniel Nos (xnosda00)
 */

#ifndef _PARSER_H_
#define _PARSER_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "dArray.h"
#include "dString.h"
#include "scanner.h"
#include "token.h"
#include "types.h"

typedef enum {
    ParserResult_OK,
    ParserResult_LexicalError,
    ParserResult_SyntaxError,
    ParserResult_InternalError
} ParserResult;

typedef struct {
    String *name;
    DataType type;
} Parameter;

typedef struct {
    struct Node *pattern;
    struct Node *guard;
    struct Node *body;
} MatchCase;

typedef struct {
    String *name;
    DataType type;
} DataClassField;

typedef enum {
    Scope,
    FunctionDeclaration,
    VariableDeclaration,
    Assignment,
    ExpressionStatement,
    Return,
    If,
    While,
    For,
    Literal,
    VariableReference,
    FunctionCall,
    UnaryOperation,
    BinaryOperation,
    FieldAccess,
    IndexAccess,
    ListLiteral,
    Lambda,
    Match,
    DataClassDeclaration
} NodeType;

typedef struct Node {
    NodeType type;
    union {
        struct {
            Array *statements;
        } scope;

        struct {
            String *name;
            bool isMain;
            Array *parameters;
            bool hasReturnType;
            DataType returnType;
            struct Node *body;
        } function;

        struct {
            String *name;
            bool isMutable;
            bool hasType;
            DataType type;
            struct Node *initializer;
        } variable;

        struct {
            String *name;
            struct Node *value;
        } assignment;

        struct {
            struct Node *expression;
        } expressionStatement;

        struct {
            struct Node *value;
        } returnStatement;

        struct {
            struct Node *condition;
            struct Node *thenBody;
            struct Node *elseBody;
            bool isExpression;
        } ifStatement;

        struct {
            struct Node *condition;
            struct Node *body;
        } whileStatement;

        struct {
            String *variable;
            struct Node *from;
            struct Node *to;
            struct Node *step;
            bool inclusive;
            Array *guards;
            struct Node *body;
        } forStatement;

        struct {
            DataType type;
            String *value;
        } literal;

        struct {
            String *name;
        } variableReference;

        struct {
            String *name;
            Array *arguments;
        } functionCall;

        struct {
            TokenType operator;
            struct Node *operand;
        } unary;

        struct {
            TokenType operator;
            struct Node *left;
            struct Node *right;
        } binary;

        struct {
            struct Node *object;
            String *field;
        } fieldAccess;

        struct {
            struct Node *object;
            struct Node *index;
        } indexAccess;

        struct {
            Array *elements;
        } listLiteral;

        struct {
            Array *parameters;
            struct Node *body;
        } lambda;

        struct {
            struct Node *subject;
            Array *cases;
        } match;

        struct {
            String *name;
            Array *fields;
        } dataClass;
    };
} Node;

typedef struct {
    Node globalScope;
    int mainFunctionIndex;
} Program;

void node_clear(Node *node);
void node_free(Node *node);
void program_clear(Program *program);

typedef struct {
    size_t errorCount;
    size_t maxErrors;
    ParserResult result;

    Scanner *scanner;
    Token current;
    Token next;
} Parser;

Parser *parser_new(size_t maxErrors);
void parser_free(Parser *parser);
ParserResult parser_parse(Parser *parser, Program *program);

#endif
