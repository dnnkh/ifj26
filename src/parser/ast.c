#include "parser_internal.h"

#include <stdlib.h>

void freeParameter(void *item) {
    Parameter *parameter = item;
    if (parameter->name) {
        string_free(parameter->name);
    }
    free(parameter);
}

static void freeNodeItem(void *item) {
    node_free(item);
}

static void freeMatchCase(void *item) {
    MatchCase *matchCase = item;
    node_free(matchCase->pattern);
    node_free(matchCase->guard);
    node_free(matchCase->body);
    free(matchCase);
}

static void freeDataClassField(void *item) {
    DataClassField *field = item;
    if (field->name) {
        string_free(field->name);
    }
    free(field);
}

void node_clear(Node *node) {
    if (!node) {
        return;
    }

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
            node_free(node->function.body);
            break;

        case VariableDeclaration:
            if (node->variable.name) {
                string_free(node->variable.name);
            }
            node_free(node->variable.initializer);
            break;

        case Assignment:
            if (node->assignment.name) {
                string_free(node->assignment.name);
            }
            node_free(node->assignment.value);
            break;

        case ExpressionStatement:
            node_free(node->expressionStatement.expression);
            break;

        case Return:
            node_free(node->returnStatement.value);
            break;

        case If:
            node_free(node->ifStatement.condition);
            node_free(node->ifStatement.thenBody);
            node_free(node->ifStatement.elseBody);
            break;

        case While:
            node_free(node->whileStatement.condition);
            node_free(node->whileStatement.body);
            break;

        case For:
            if (node->forStatement.variable) {
                string_free(node->forStatement.variable);
            }
            node_free(node->forStatement.from);
            node_free(node->forStatement.to);
            node_free(node->forStatement.step);
            if (node->forStatement.guards) {
                array_free(node->forStatement.guards, freeNodeItem);
            }
            node_free(node->forStatement.body);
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
            node_free(node->unary.operand);
            break;

        case BinaryOperation:
            node_free(node->binary.left);
            node_free(node->binary.right);
            break;

        case FieldAccess:
            node_free(node->fieldAccess.object);
            if (node->fieldAccess.field) {
                string_free(node->fieldAccess.field);
            }
            break;

        case IndexAccess:
            node_free(node->indexAccess.object);
            node_free(node->indexAccess.index);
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
            node_free(node->lambda.body);
            break;

        case Match:
            node_free(node->match.subject);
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
    if (!node) {
        return;
    }

    node_clear(node);
    free(node);
}

void program_clear(Program *program) {
    if (!program) {
        return;
    }

    node_clear(&program->globalScope);
}
