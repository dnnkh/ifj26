/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  debug.c - ladicí výpis AST
 * Autor:   Daniel Nos (xnosda00)
 */

#include "debug.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void printNode(Node *node, char *prefix, bool isLast);

static char *typeName(DataType type) {
    switch (type) {
        case Type_Int:
            return "Int";
        case Type_Double:
            return "Double";
        case Type_String:
            return "String";
        case Type_Unit:
            return "Unit";
        case Type_Boolean:
            return "Boolean";
        case Type_Unknown:
            return "Unknown";
        case Type_Any:
            return "Any";
    }

    return "Unknown";
}

static const char *operatorName(TokenType type) {
    return TokenTypeToString[type] ? TokenTypeToString[type] : "?";
}

static char *makeChildPrefix(char *prefix, bool isLast) {
    assert(prefix != NULL);

    char *suffix = isLast ? "    " : "│   ";
    char *result = malloc(strlen(prefix) + strlen(suffix) + 1);
    if (!result) {
        return NULL;
    }

    strcpy(result, prefix);
    strcat(result, suffix);
    return result;
}

static void printChild(char *name, Node *child, char *prefix, bool isLast) {
    assert(name != NULL);
    assert(prefix != NULL);

    printf("%s%s%s\n", prefix, isLast ? "└── " : "├── ", name);

    if (!child) {
        return;
    }

    char *next = makeChildPrefix(prefix, isLast);
    if (!next) {
        return;
    }

    printNode(child, next, true);
    free(next);
}

static void printNodeArray(Array *nodes, char *prefix) {
    assert(nodes != NULL);
    assert(prefix != NULL);

    size_t count = array_length(nodes);
    for (size_t i = 0; i < count; i++) {
        printNode(array_get(nodes, i), prefix, i + 1 == count);
    }
}

static void printParameterArray(Array *parameters, char *prefix) {
    assert(parameters != NULL);
    assert(prefix != NULL);

    size_t count = array_length(parameters);
    for (size_t i = 0; i < count; i++) {
        Parameter *parameter = array_get(parameters, i);
        printf("%s%sParameter %s: %s\n", prefix, i + 1 == count ? "└── " : "├── ",
               parameter->name ? parameter->name->string : "?", typeName(parameter->type));
    }
}

static void printMatchCaseArray(Array *cases, char *prefix) {
    assert(cases != NULL);
    assert(prefix != NULL);

    size_t count = array_length(cases);
    for (size_t i = 0; i < count; i++) {
        MatchCase *matchCase = array_get(cases, i);
        printf("%s%sCase\n", prefix, i + 1 == count ? "└── " : "├── ");

        char *next = makeChildPrefix(prefix, i + 1 == count);
        if (!next) {
            continue;
        }

        size_t children = 0;
        if (matchCase->pattern) {
            children++;
        }
        if (matchCase->guard) {
            children++;
        }
        if (matchCase->body) {
            children++;
        }

        if (matchCase->pattern) {
            printChild("Pattern", matchCase->pattern, next, --children == 0);
        }
        if (matchCase->guard) {
            printChild("Guard", matchCase->guard, next, --children == 0);
        }
        if (matchCase->body) {
            printChild("Body", matchCase->body, next, --children == 0);
        }

        free(next);
    }
}

static void printDataClassFieldArray(Array *fields, char *prefix) {
    assert(fields != NULL);
    assert(prefix != NULL);

    size_t count = array_length(fields);
    for (size_t i = 0; i < count; i++) {
        DataClassField *field = array_get(fields, i);
        printf("%s%sField %s: %s\n",
            prefix,
            i + 1 == count ? "└── " : "├── ",
            field->name ? field->name->string : "?",
            typeName(field->type)
        );
    }
}

static void printNode(Node *node, char *prefix, bool isLast) {
    assert(prefix != NULL);

    if (!node) {
        printf("%s%s(null)\n", prefix, isLast ? "└── " : "├── ");
        return;
    }

    printf("%s%s", prefix, isLast ? "└── " : "├── ");

    switch (node->type) {
        case Scope:
            printf("Scope\n");
            break;

        case FunctionDeclaration:
            printf("FunctionDeclaration %s%s",
                   node->function.name ? node->function.name->string : "?",
                   node->function.isMain ? " (main)" : ""
            );
            if (node->function.hasReturnType) {
                printf(" : %s", typeName(node->function.returnType));
            }
            printf("\n");
            break;

        case VariableDeclaration:
            printf("VariableDeclaration %s %s",
                   node->variable.isMutable ? "var" : "val",
                   node->variable.name ? node->variable.name->string : "?"
            );
            if (node->variable.hasType) {
                printf(" : %s", typeName(node->variable.type));
            }
            printf("\n");
            break;

        case Assignment:
            printf("Assignment %s\n", node->assignment.name ? node->assignment.name->string : "?");
            break;

        case ExpressionStatement:
            printf("ExpressionStatement\n");
            break;

        case Return:
            printf("Return\n");
            break;

        case If:
            printf("If%s\n", node->ifStatement.isExpression ? "Expression" : "");
            break;

        case While:
            printf("While\n");
            break;

        case For:
            printf("For %s %s\n",
                   node->forStatement.variable ? node->forStatement.variable->string : "?",
                   node->forStatement.inclusive ? "to" : "until"
            );
            break;

        case Literal:
            printf("Literal %s", typeName(node->literal.type));
            if (node->literal.value) {
                printf(" %s", node->literal.value->string);
            }
            printf("\n");
            break;

        case VariableReference:
            printf("VariableReference %s\n",
                   node->variableReference.name ? node->variableReference.name->string : "?");
            break;

        case FunctionCall:
            printf("FunctionCall %s\n", node->functionCall.name ? node->functionCall.name->string : "?");
            break;

        case UnaryOperation:
            printf("UnaryOperation %s\n", operatorName(node->unary.operator));
            break;

        case BinaryOperation:
            printf("BinaryOperation %s\n", operatorName(node->binary.operator));
            break;

        case FieldAccess:
            printf("FieldAccess %s\n", node->fieldAccess.field ? node->fieldAccess.field->string : "?");
            break;

        case IndexAccess:
            printf("IndexAccess\n");
            break;

        case ListLiteral:
            printf("ListLiteral\n");
            break;

        case Lambda:
            printf("Lambda\n");
            break;

        case Match:
            printf("Match\n");
            break;

        case DataClassDeclaration:
            printf("DataClassDeclaration %s\n",
                   node->dataClass.name ? node->dataClass.name->string : "?");
            break;
    }

    char *next = makeChildPrefix(prefix, isLast);
    if (!next) {
        return;
    }

    switch (node->type) {
        case Scope:
            if (node->scope.statements) {
                printNodeArray(node->scope.statements, next);
            }
            break;

        case FunctionDeclaration:
            if (node->function.parameters) {
                printParameterArray(node->function.parameters, next);
            }
            printNode(node->function.body, next, true);
            break;

        case VariableDeclaration:
            printChild("Initializer", node->variable.initializer, next, true);
            break;

        case Assignment:
            printChild("Value", node->assignment.value, next, true);
            break;

        case ExpressionStatement:
            printNode(node->expressionStatement.expression, next, true);
            break;

        case Return:
            printNode(node->returnStatement.value, next, true);
            break;

        case If:
            printChild("Condition", node->ifStatement.condition, next, false);
            printChild("Then", node->ifStatement.thenBody, next, false);
            printChild("Else", node->ifStatement.elseBody, next, true);
            break;

        case While:
            printChild("Condition", node->whileStatement.condition, next, false);
            printChild("Body", node->whileStatement.body, next, true);
            break;

        case For: {
            size_t guardCount = node->forStatement.guards ? array_length(node->forStatement.guards) : 0;
            size_t children = (node->forStatement.from ? 1 : 0) +
                              (node->forStatement.to ? 1 : 0) +
                              (node->forStatement.step ? 1 : 0) +
                              (node->forStatement.body ? 1 : 0) +
                              guardCount;

            if (node->forStatement.from) {
                printChild("From", node->forStatement.from, next, --children == 0);
            }
            if (node->forStatement.to) {
                printChild("To", node->forStatement.to, next, --children == 0);
            }
            if (node->forStatement.step) {
                printChild("Step", node->forStatement.step, next, --children == 0);
            }
            if (node->forStatement.guards) {
                for (size_t i = 0; i < guardCount; i++) {
                    printChild("Guard", array_get(node->forStatement.guards, i), next, --children == 0);
                }
            }
            if (node->forStatement.body) {
                printChild("Body", node->forStatement.body, next, --children == 0);
            }
            break;
        }

        case Literal:
        case VariableReference:
            break;

        case FunctionCall:
            if (node->functionCall.arguments) {
                printNodeArray(node->functionCall.arguments, next);
            }
            break;

        case UnaryOperation:
            printChild("Operand", node->unary.operand, next, true);
            break;

        case BinaryOperation:
            printChild("Left", node->binary.left, next, false);
            printChild("Right", node->binary.right, next, true);
            break;

        case FieldAccess:
            printChild("Object", node->fieldAccess.object, next, true);
            break;

        case IndexAccess:
            printChild("Object", node->indexAccess.object, next, false);
            printChild("Index", node->indexAccess.index, next, true);
            break;

        case ListLiteral:
            if (node->listLiteral.elements) {
                printNodeArray(node->listLiteral.elements, next);
            }
            break;

        case Lambda:
            if (node->lambda.parameters) {
                printParameterArray(node->lambda.parameters, next);
            }
            printNode(node->lambda.body, next, true);
            break;

        case Match: {
            size_t caseCount = node->match.cases ? array_length(node->match.cases) : 0;
            printChild("Subject", node->match.subject, next, caseCount == 0);
            if (node->match.cases) {
                printMatchCaseArray(node->match.cases, next);
            }
            break;
        }

        case DataClassDeclaration:
            if (node->dataClass.fields) {
                printDataClassFieldArray(node->dataClass.fields, next);
            }
            break;
    }

    free(next);
}

void debug_printAST(Program *program) {
    assert(program != NULL);

    printf("Program\n");
    printNode(&program->globalScope, "", true);
}
