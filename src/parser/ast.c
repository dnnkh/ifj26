/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  ast.c - tvorba a uvolňování uzlů AST
 * Autor:   Daniel Nos (xnosda00)
 */

#include "parser_internal.h"

#include <assert.h>
#include <stdlib.h>

Node *node_new(Parser *parser, NodeType type) {
    assert(parser != NULL);

    Node *node = malloc(sizeof(Node));
    if (!node) {
        reportInternalError(parser, "Out of memory.");
        return NULL;
    }

    node->type = type;
    return node;
}

Node *node_newOperator(Node *left, Node *right, TokenType operator) {
    assert(left != NULL);
    assert(right != NULL);

    Node *node = malloc(sizeof(Node));
    if (!node) {
        node_free(left);
        node_free(right);
        return NULL;
    }

    node->type = BinaryOperation;
    node->binary.operator = operator;
    node->binary.left = left;
    node->binary.right = right;
    return node;
}

void freeParameter(void *item) {
    assert(item != NULL);

    Parameter *parameter = item;
    if (parameter->name) {
        string_free(parameter->name);
    }
    free(parameter);
}

void freeNodeItem(void *item) {
    assert(item != NULL);

    node_free(item);
}

static void freeMatchCase(void *item) {
    assert(item != NULL);

    MatchCase *matchCase = item;
    if (matchCase->pattern) {
        node_free(matchCase->pattern);
    }
    if (matchCase->guard) {
        node_free(matchCase->guard);
    }
    if (matchCase->body) {
        node_free(matchCase->body);
    }
    free(matchCase);
}

static void freeDataClassField(void *item) {
    assert(item != NULL);

    DataClassField *field = item;
    if (field->name) {
        string_free(field->name);
    }
    free(field);
}

void node_clear(Node *node) {
    assert(node != NULL);

    switch (node->type) {
        case Scope:
            if (node->scope.statements) {
                array_free(node->scope.statements, freeNodeItem);
            }
            break;

        case FunctionDeclaration:
            if (node->function.name) {
                string_free(node->function.name);
            }
            if (node->function.parameters) {
                array_free(node->function.parameters, freeParameter);
            }
            if (node->function.body) {
                node_free(node->function.body);
            }
            break;

        case VariableDeclaration:
            if (node->variable.name) {
                string_free(node->variable.name);
            }
            if (node->variable.initializer) {
                node_free(node->variable.initializer);
            }
            break;

        case Assignment:
            if (node->assignment.name) {
                string_free(node->assignment.name);
            }
            if (node->assignment.value) {
                node_free(node->assignment.value);
            }
            break;

        case ExpressionStatement:
            if (node->expressionStatement.expression) {
                node_free(node->expressionStatement.expression);
            }
            break;

        case Return:
            if (node->returnStatement.value) {
                node_free(node->returnStatement.value);
            }
            break;

        case If:
            if (node->ifStatement.condition) {
                node_free(node->ifStatement.condition);
            }
            if (node->ifStatement.thenBody) {
                node_free(node->ifStatement.thenBody);
            }
            if (node->ifStatement.elseBody) {
                node_free(node->ifStatement.elseBody);
            }
            break;

        case While:
            if (node->whileStatement.condition) {
                node_free(node->whileStatement.condition);
            }
            if (node->whileStatement.body) {
                node_free(node->whileStatement.body);
            }
            break;

        case For:
            if (node->forStatement.variable) {
                string_free(node->forStatement.variable);
            }
            if (node->forStatement.from) {
                node_free(node->forStatement.from);
            }
            if (node->forStatement.to) {
                node_free(node->forStatement.to);
            }
            if (node->forStatement.step) {
                node_free(node->forStatement.step);
            }
            if (node->forStatement.guards) {
                array_free(node->forStatement.guards, freeNodeItem);
            }
            if (node->forStatement.body) {
                node_free(node->forStatement.body);
            }
            break;

        case Literal:
            if (node->literal.value) {
                string_free(node->literal.value);
            }
            break;

        case VariableReference:
            if (node->variableReference.name) {
                string_free(node->variableReference.name);
            }
            break;

        case FunctionCall:
            if (node->functionCall.name) {
                string_free(node->functionCall.name);
            }
            if (node->functionCall.arguments) {
                array_free(node->functionCall.arguments, freeNodeItem);
            }
            break;

        case UnaryOperation:
            if (node->unary.operand) {
                node_free(node->unary.operand);
            }
            break;

        case BinaryOperation:
            if (node->binary.left) {
                node_free(node->binary.left);
            }
            if (node->binary.right) {
                node_free(node->binary.right);
            }
            break;

        case FieldAccess:
            if (node->fieldAccess.object) {
                node_free(node->fieldAccess.object);
            }
            if (node->fieldAccess.field) {
                string_free(node->fieldAccess.field);
            }
            break;

        case IndexAccess:
            if (node->indexAccess.object) {
                node_free(node->indexAccess.object);
            }
            if (node->indexAccess.index) {
                node_free(node->indexAccess.index);
            }
            break;

        case ListLiteral:
            if (node->listLiteral.elements) {
                array_free(node->listLiteral.elements, freeNodeItem);
            }
            break;

        case Lambda:
            if (node->lambda.parameters) {
                array_free(node->lambda.parameters, freeParameter);
            }
            if (node->lambda.body) {
                node_free(node->lambda.body);
            }
            break;

        case Match:
            if (node->match.subject) {
                node_free(node->match.subject);
            }
            if (node->match.cases) {
                array_free(node->match.cases, freeMatchCase);
            }
            break;

        case DataClassDeclaration:
            if (node->dataClass.name) {
                string_free(node->dataClass.name);
            }
            if (node->dataClass.fields) {
                array_free(node->dataClass.fields, freeDataClassField);
            }
            break;
    }
}

void node_free(Node *node) {
    assert(node != NULL);

    node_clear(node);
    free(node);
}

void program_clear(Program *program) {
    assert(program != NULL);

    node_clear(&program->globalScope);
}
