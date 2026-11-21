/*
 * Soubor: Sémantická analýza 
 * Autor:   Mariana Akhmetshina (xakhmem00)
 */

#include "semantic.h"
#include "parser.h"    
#include "symtable.h"  
#include <stdbool.h>
#include "exitCode.h"

/* Kontext sémantické analýzy */
typedef struct {
    Symtable *functions;
    ScopeStack *scopes;
    int error;
} SemContext;

static void sem_set_error(SemContext *ctx, int code)
{
    if (ctx->error != OK) {
        return;
    }

    ctx->error = code;
}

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

/* vrátí typ výsledku unární operace nebo Type_Unknown při chybě 6 */
static DataType sem_unary_type(DataType operand)
{
    if (is_numeric(operand)) {
        return operand;
    }
    return Type_Unknown;
}

/* je actual kompatibilní s expected */
static bool sem_compatible(DataType expected, DataType actual)
{
    return expected == Type_Any || expected == actual ||
    (expected == Type_Double && actual == Type_Int);
}

/* vrátí typ výrazu; při chybě ji zaznamená a vrátí Type_Unknown */
static DataType sem_expr_type(SemContext *ctx, Node *node)
{
    switch (node->type) {
        case Literal:
            return node->literal.type;

        case VariableReference: {
            SymbolData *rez = scope_lookup(ctx->scopes,
            node->variableReference.name->string);
            if (rez == NULL) {
                sem_set_error(ctx, UndefinedSymbol);
                return Type_Unknown;
            }
            return rez->type;
        }

        case BinaryOperation: {
            DataType left = sem_expr_type(ctx, node->binary.left);
            DataType right = sem_expr_type(ctx, node->binary.right);

                if (left == Type_Unknown || right == Type_Unknown) {
                    return Type_Unknown;
                }

            DataType result = sem_binary_type(node->binary.operator, left, right);

                if (result == Type_Unknown) {
                    sem_set_error(ctx, TypeError);
                }

            return result;
            }
            
        case UnaryOperation: {
            DataType operand = sem_expr_type(ctx, node->unary.operand);
            if (operand == Type_Unknown) {
                return Type_Unknown;
            }

            DataType result = sem_unary_type(operand);
            if (result == Type_Unknown) {
                sem_set_error(ctx, TypeError);
            }
            return result;
        }

        case FunctionCall: {
            SymbolData *fn = symtable_search(
                ctx->functions, node->functionCall.name->string
                );
                
                if (fn == NULL) {
                    sem_set_error(ctx, UndefinedSymbol);
                    return Type_Unknown;
                }
                
                size_t argc = array_length(node->functionCall.arguments);
                if (fn->param_count < 0 || argc != (size_t)fn->param_count) {
                    sem_set_error(ctx, ArgumentError);
                    return Type_Unknown;
                }
                
                for (size_t i = 0; i < argc; i++) {
                    Node *arg = array_get(node->functionCall.arguments, i);
                    DataType actual = sem_expr_type(ctx, arg);
                    if (actual == Type_Unknown) {
                        return Type_Unknown;
                    }
                    
                    if (!sem_compatible(fn->param_types[i], actual)) {
                        sem_set_error(ctx, ArgumentError);
                        return Type_Unknown;
                    }
                }
                return fn->type;
            }
            default:
            return Type_Unknown;
    }
}

/* zkontroluje že podmínka if/while je typu Boolean */
static bool sem_check_condition(SemContext *ctx, Node *condition)
{
    DataType type = sem_expr_type(ctx, condition);

    if (type == Type_Unknown) {
        return false;
    }
    if (type != Type_Boolean) {
        sem_set_error(ctx, TypeError);
        return false;
    }

    return true;
}

/* zkontroluje jeden příkaz */
static void sem_statement(SemContext *ctx, Node *node)
{
    if (ctx->error != OK) {
        return;
    }

    switch (node->type) {
        case VariableDeclaration: {
            DataType initializer_type =
                sem_expr_type(ctx, node->variable.initializer);

            if (initializer_type == Type_Unknown) {
                return;
            }

            if (initializer_type == Type_Boolean) {
                sem_set_error(ctx, TypeError);
                return;
            }

            DataType variable_type = initializer_type;

            if (node->variable.hasType) {
                variable_type = node->variable.type;
                if (!sem_compatible(variable_type, initializer_type)) {
                    sem_set_error(ctx, TypeError);
                    return;
                }
            }

            SymbolData data = {0};
            data.kind = SYM_VARIABLE;
            data.type = variable_type;
            data.modifiable = node->variable.isMutable;

            if (!scope_insert(ctx->scopes, node->variable.name->string, data)) {
                sem_set_error(ctx, RedeclarationOfSymbol);
            }
            return;
        }

        case Assignment: {
            SymbolData *var = scope_lookup(ctx->scopes, node->assignment.name->string);
            if (var == NULL) {
                sem_set_error(ctx, UndefinedSymbol);
                return;
            }

            if (!var->modifiable) {
                sem_set_error(ctx, InvalidAssignment);
                return;
            }

            DataType value_type = sem_expr_type(ctx, node->assignment.value);
            if (value_type == Type_Unknown) {
                return;
            }

            if (!sem_compatible(var->type, value_type)) {
                sem_set_error(ctx, TypeError);
            }

            return;
        }

        case Scope: {
            scope_push(ctx->scopes);

            size_t count = array_length(node->scope.statements);
            for (size_t i = 0; i < count; i++) {
                Node *statement = array_get(node->scope.statements, i);
                sem_statement(ctx, statement);

                if (ctx->error != OK) {
                    break;
                }
            }

            scope_pop(ctx->scopes);
            return;
        }

        case ExpressionStatement:
            sem_expr_type(ctx, node->expressionStatement.expression);
            return;

        case If:
            if (!sem_check_condition(ctx, node->ifStatement.condition)) {
                return;
            }

            sem_statement(ctx, node->ifStatement.thenBody);
            if (node->ifStatement.elseBody != NULL) {
                sem_statement(ctx, node->ifStatement.elseBody);
            }
            return;

        case While:
            if (sem_check_condition(ctx, node->whileStatement.condition)) {
                sem_statement(ctx, node->whileStatement.body);
            }
            return;

        default:
            break;
    }
}
