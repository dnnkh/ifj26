/* Precedenční syntaktická analýza výrazů
 * Autor: Oleg Semenov (x239664)
 */

#include <stdbool.h>
#include <stdlib.h>
#include "parser_internal.h"
#define PREC_STACK_MAX 256

/* Symboly precedenční tabulky */
typedef enum {
    PREC_MUL_DIV = 0,
    PREC_ADD_SUB,
    PREC_REL,
    PREC_EQ,
    PREC_LPAREN,
    PREC_RPAREN,
    PREC_OPERAND,
    PREC_END,
    PREC_UNARY_MINUS
} PrecSymbol;

/* Akce v precedenční tabulce */
typedef enum {
    PREC_SHIFT,
    PREC_REDUCE,
    PREC_EQUAL,
    PREC_ERROR,
    PREC_OK
} PrecAction;

/* Precedenční tabulka */
static const PrecAction prec_table[9][9] = {
    {PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT},
    {PREC_SHIFT, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT},
    {PREC_SHIFT, PREC_SHIFT, PREC_ERROR, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT},
    {PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERROR, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT},
    {PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_EQUAL, PREC_SHIFT, PREC_ERROR, PREC_SHIFT},
    {PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_ERROR, PREC_REDUCE, PREC_ERROR, PREC_REDUCE, PREC_ERROR},
    {PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_ERROR, PREC_REDUCE, PREC_ERROR, PREC_REDUCE, PREC_ERROR},
    {PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_SHIFT, PREC_ERROR, PREC_SHIFT, PREC_OK, PREC_SHIFT},
    {PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT, PREC_REDUCE, PREC_SHIFT}
};

/* Převede token na symbol tabulky */
static PrecSymbol get_symbol(Token token, bool expect_operand)
{
    switch (token.type)
    {
        case TT_OP_Star:
        case TT_OP_Backslash:
            return PREC_MUL_DIV;

        case TT_OP_Plus:
            return PREC_ADD_SUB;

        case TT_OP_Minus:
            return expect_operand ? PREC_UNARY_MINUS : PREC_ADD_SUB;

        case TT_OP_Lower:
        case TT_OP_LowerEqual:
        case TT_OP_Greater:
        case TT_OP_GreaterEqual:
            return PREC_REL;

        case TT_OP_Equal:
        case TT_OP_NotEqual:
            return PREC_EQ;

        case TT_LeftParenthesis:
            return PREC_LPAREN;

        case TT_RightParenthesis:
            return PREC_RPAREN;

        case TT_L_Int:
        case TT_L_Double:
        case TT_L_String:
        case TT_L_Unit:
        case TT_Identifier:
            return PREC_OPERAND;

        default:
            return PREC_END;
    }
}
/* Druh prvku na zásobníku PSA */
typedef enum {
    ITEM_TERMINAL,     
    ITEM_NONTERMINAL,  
    ITEM_MARKER   
} PrecItemType;

/* Prvek zásobníku PSA */
typedef struct {
    PrecItemType type;
    PrecSymbol symbol;
    Token token;
    Node *node;
} PrecItem;

typedef struct {
    PrecItem items[PREC_STACK_MAX];
    int top; // Počet prvků = index prvního volného místa
} PrecStack;


static void stack_init(PrecStack *s)
{
    s->top = 0;
    PrecItem item = {0};
    item.type = ITEM_TERMINAL;
    item.symbol = PREC_END;
    s->items[s->top++] = item;
}

static bool stack_push(PrecStack *s, PrecItem item)
{
    if (s->top >= PREC_STACK_MAX)
        return false;

    s->items[s->top++] = item;
    return true;
}

static PrecItem *stack_top_terminal(PrecStack *s)
{
    for (int i = s->top - 1; i >= 0; i--)
    {
        if (s->items[i].type == ITEM_TERMINAL)
            return &s->items[i];
    }

    return NULL;
}

static bool stack_insert_marker(PrecStack *s)
{
    if (s->top >= PREC_STACK_MAX) {
        return false;
    }
    int pos = s->top - 1;
    while (pos >= 0 && s->items[pos].type != ITEM_TERMINAL)
        pos--;
    if (pos < 0) {
        return false;
    }

    pos++;
    for (int i = s->top; i > pos; i--)
        s->items[i] = s->items[i - 1];
    PrecItem marker = {0};
    marker.type = ITEM_MARKER;
    s->items[pos] = marker;
    s->top++;

    return true;
}

/* Uvolní všechny prvky zásobníku (při chybě) */
static void stack_free(PrecStack *s)
{
    for (int i = 0; i < s->top; i++) {
        if (s->items[i].type == ITEM_NONTERMINAL) {
            node_free(s->items[i].node);
        } else if (s->items[i].type == ITEM_TERMINAL && 
            s->items[i].token.value != NULL) {
            string_free(s->items[i].token.value);
        }
    }
    s->top = 0;
}

/* Redukce handle na zásobníku podle pravidel:
 *   E -> i,  E -> -E,  E -> (E),  E -> E op E */
static bool reduce(PrecStack *s)
{
    /* Najít poslední < */
    int pos = s->top - 1;
    while (pos >= 0 && s->items[pos].type != ITEM_MARKER) {
        pos--;
    }
    if (pos < 0) {
        return false;
    }

    int len = s->top - pos - 1;

    /* E -> i */
    if (len == 1) {
        PrecItem *item = &s->items[pos + 1];

        if (item->type != ITEM_TERMINAL || item->symbol != PREC_OPERAND) {
            return false;
        }

        Node *node = malloc(sizeof(Node));
        if (node == NULL) {
            return false;
        }

        if (item->token.type == TT_Identifier) {
            node->type = VariableReference;
            node->variableReference.name = item->token.value;
        } else {
            node->type = Literal;
            node->literal.value = item->token.value;

            switch (item->token.type) {
                case TT_L_Int:
                    node->literal.type = Type_Int;
                    break;
                case TT_L_Double:
                    node->literal.type = Type_Double;
                    break;
                case TT_L_String:
                    node->literal.type = Type_String;
                    break;
                case TT_L_Unit:
                    node->literal.type = Type_Unit;
                    break;
                default:
                    free(node);
                    return false;
            }
        }

        PrecItem result = {0};
        result.type = ITEM_NONTERMINAL;
        result.node = node;

        s->items[pos] = result;
        s->top = pos + 1;
        return true;
    }

    /* E -> - E */
    if (len == 2) {
        PrecItem *first = &s->items[pos + 1];
        PrecItem *second = &s->items[pos + 2];

        if (first->type == ITEM_TERMINAL &&
            first->symbol == PREC_UNARY_MINUS &&
            second->type == ITEM_NONTERMINAL) {

            Node *node = malloc(sizeof(Node));
            if (node == NULL) {
                return false;
            }

            node->type = UnaryOperation;
            node->unary.operator = TT_OP_Minus;
            node->unary.operand = second->node;

            if (first->token.value) {
                string_free(first->token.value);
            }

            PrecItem result = {0};
            result.type = ITEM_NONTERMINAL;
            result.node = node;

            s->items[pos] = result;
            s->top = pos + 1;
            return true;
        }
    }

    if (len == 3) {
        PrecItem *first = &s->items[pos + 1];
        PrecItem *second = &s->items[pos + 2];
        PrecItem *third = &s->items[pos + 3];

        /* E -> (E) */
        if (first->type == ITEM_TERMINAL &&
            first->symbol == PREC_LPAREN &&
            second->type == ITEM_NONTERMINAL &&
            third->type == ITEM_TERMINAL &&
            third->symbol == PREC_RPAREN) {

            if (first->token.value) {
                string_free(first->token.value);
            }
            if (third->token.value) {
                string_free(third->token.value);
            }

            PrecItem result = {0};
            result.type = ITEM_NONTERMINAL;
            result.node = second->node;

            s->items[pos] = result;
            s->top = pos + 1;
            return true;
        }

        /* E -> E op E */
        if (first->type == ITEM_NONTERMINAL &&
            second->type == ITEM_TERMINAL &&
            (second->symbol == PREC_MUL_DIV ||
             second->symbol == PREC_ADD_SUB ||
             second->symbol == PREC_REL ||
             second->symbol == PREC_EQ) &&
            third->type == ITEM_NONTERMINAL) {

            Node *node = malloc(sizeof(Node));
            if (node == NULL) {
                return false;
            }

            node->type = BinaryOperation;
            node->binary.operator = second->token.type;
            node->binary.left = first->node;
            node->binary.right = third->node;

            if (second->token.value) {
                string_free(second->token.value);
            }

            PrecItem result = {0};
            result.type = ITEM_NONTERMINAL;
            result.node = node;

            s->items[pos] = result;
            s->top = pos + 1;
            return true;
        }
    }

    return false;
}
/* Hlášení syntaktické chyby */
static void report_error(Parser *parser, char *message)
{
    if (reportSyntaxError(parser, message)) {
        return;
    }
    recoverToNewline(parser);
}

/* Zpracování volání funkce uvnitř výrazu */
static Node *parse_call(Parser *parser)
{
    Node *node = malloc(sizeof(Node));
    if (node == NULL) {
        return NULL;
    }

    node->type = FunctionCall;
    node->functionCall.name = parser->current.value;
    parser->current.value = NULL;

    node->functionCall.arguments = array_new(4);
    if (node->functionCall.arguments == NULL) {
        goto error;
    }

    if (advance(parser)) {              // na '(' nebo '()'
        goto error;
    }

    if (parser->current.type == TT_L_Unit) {
        if (advance(parser)) {
            goto error;
        }

        return node;
    }

    if (parser->current.type != TT_LeftParenthesis) {
        report_error(parser, "Expected '(' in the function call.");
        goto error;
    }

    if (advance(parser)) {              // první argument nebo ')'
        goto error;
    }

    if (parser->current.type != TT_RightParenthesis) {
        while (true)
        {
            Node *arg = parseExpression(parser);
            if (arg == NULL) {
                goto error;
            }

            if (!array_append(node->functionCall.arguments, arg)) {
                node_free(arg);
                goto error;
            }

            if (parser->current.type == TT_Comma) {
                if (advance(parser)) {
                    goto error;
                }
            } else {
                break;
            }
        }
    }

    if (parser->current.type != TT_RightParenthesis) {
        report_error(parser, "Expected ')' in the function call.");
        goto error;
    }

    if (advance(parser)) {
        goto error;
    }

    return node;

    error:
    node_free(node);
    return NULL;
}

/* Precedenční syntaktická analýza výrazu */
Node *parseExpression(Parser *parser)
{
    PrecStack stack;
    stack_init(&stack);
    int depth = 0;
     char *message = NULL;

    while (true)
    {
        PrecItem *top = &stack.items[stack.top - 1];
        bool expect_operand = true;

        if (top->type == ITEM_NONTERMINAL) {
            expect_operand = false;
        } else if (top->type == ITEM_TERMINAL) {
            if (top->symbol == PREC_OPERAND || top->symbol == PREC_RPAREN) {
                expect_operand = false;
            }
        }

        PrecItem *a = stack_top_terminal(&stack);
        if (a == NULL) {
            goto error;
        }

        PrecSymbol b = get_symbol(parser->current, expect_operand);

        if (b == PREC_RPAREN && depth == 0) {
            b = PREC_END;
        }

        PrecAction action = prec_table[a->symbol][b];

        switch (action)
        {
                case PREC_SHIFT:
                {
                /* volání funkce: identifikátor za kterým následuje '(' */
                if (b == PREC_OPERAND &&
                    parser->current.type == TT_Identifier &&
                    (parser->next.type == TT_LeftParenthesis || 
                    parser->next.type == TT_L_Unit)) {

                    Node *call = parse_call(parser);
                    if (call == NULL) {
                        goto error;
                    }

                    PrecItem item = {0};
                    item.type = ITEM_NONTERMINAL;
                    item.node = call;

                    if (!stack_push(&stack, item)) {
                        node_free(call);
                        goto error;
                    }

                    break;
                }

                if (!stack_insert_marker(&stack)) {
                    goto error;
                }

                PrecItem item = {0};
                item.type = ITEM_TERMINAL;
                item.symbol = b;
                item.token = parser->current;
                parser->current.value = NULL;

                if (!stack_push(&stack, item)) {
                    goto error;
                }

                if (b == PREC_LPAREN) {
                    depth++;
                }

                if (advance(parser)) {
                    goto error;
                }

                break;
            }
            case PREC_EQUAL:
            {
                PrecItem item = {0};
                item.type = ITEM_TERMINAL;
                item.symbol = b;
                item.token = parser->current;
                parser->current.value = NULL;

                if (!stack_push(&stack, item)) {
                    goto error;
                }

                if (b == PREC_RPAREN) {
                    depth--;
                }

                if (advance(parser)) {
                    goto error;
                }

                break;
            }

            case PREC_REDUCE:
            {
                if (!reduce(&stack)) {
                    message = "Invalid expression.";
                    goto error;
                }

                break;
            }

            case PREC_OK:
            {
                if (stack.top == 2 &&
                    stack.items[0].symbol == PREC_END &&
                    stack.items[1].type == ITEM_NONTERMINAL) {
                    return stack.items[1].node;
                }

                message = "Incomplete expression.";
                goto error;
            }

            case PREC_ERROR:
                message = "Unexpected token in expression.";
                goto error;
        }
    }

    error:
    stack_free(&stack);

    if (message != NULL) {
        report_error(parser, message);
    }

    return NULL;
}

/* Je operátor relační nebo porovnávací? */
static bool is_comparison_operator(TokenType type)
{
    switch (type) {
        case TT_OP_Lower:
        case TT_OP_LowerEqual:
        case TT_OP_Greater:
        case TT_OP_GreaterEqual:
        case TT_OP_Equal:
        case TT_OP_NotEqual:
            return true;
        default:
            return false;
    }
}

/* Podmínka if/while
 * Převzato z původní verze expression.c (Daniel Nos). */
Node *parseCondition(Parser *parser)
{
    Node *condition = parseExpression(parser);
    if (condition == NULL) {
        return NULL;
    }

    if (condition->type != BinaryOperation ||
        !is_comparison_operator(condition->binary.operator)) {
        report_error(parser, "Expected a relational expression in the condition.");
        node_free(condition);
        return NULL;
    }

    return condition;
}
