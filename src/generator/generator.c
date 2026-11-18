/**
- Projekt: IFJ26
- Autor: xtomsud00 (David Tomšů)
 *
 */

#include "generator.h"
#include <string.h>

/*Zásobník podle 5. přednášky IAL*/

void InitStack(TStack *s)
{
    s->top = NULL;
}

bool IsEmpty(const TStack *s)
{
    return s->top == NULL;
}

bool Push(TStack *s, TData d)
{
    TSElem *newElem = malloc(sizeof(TSElem));
    if (!newElem)
        return false;
    newElem->data = d;
    newElem->next = s->top;
    s->top = newElem;
    return true;
}

void Pop(TStack *s)
{
    if (s->top)
    {
        TSElem *tmp = s->top;
        s->top = s->top->next;
        free(tmp);
    }
}

TData *TopPtr(TStack *s)
{
    return s->top ? &(s->top->data) : NULL;
}

void DisposeStack(TStack *s)
{
    while (!IsEmpty(s))
    {
        Pop(s);
    }
}

static void pushNode(TStack *s, Node *node)
{
    TData d = {.node = node, .label = {LBL_NONE, 0}};
    Push(s, d);
}

/*pomocné funkce pro formátování a vestavěné funkce*/

static Node *currentFunc = NULL;
static int labelCounter = 0;

static const char *getCurrentFuncPrefix(void)
{
    if (currentFunc && currentFunc->function.name && currentFunc->function.name->string)
    {
        return currentFunc->function.name->string;
    }
    return "global";
}

static void printEscapedString(const char *raw)
{
    printf("string@");
    if (!raw)
        return;
    for (size_t i = 0; raw[i] != '\0'; i++)
    {
        unsigned char c = (unsigned char)raw[i];
        if (c <= 32 || c == 35 || c == 92)
        {
            printf("\\%03u", (unsigned int)c);
        }
        else
        {
            putchar(c);
        }
    }
}

static void cleanNumericLiteral(const char *src, char *dst, size_t dstSize)
{
    size_t j = 0;
    if (!src)
    {
        dst[0] = '\0';
        return;
    }
    for (size_t i = 0; src[i] != '\0' && j + 1 < dstSize; i++)
    {
        if (src[i] != '_' && src[i] != 'd' && src[i] != 'D')
        {
            dst[j++] = src[i];
        }
    }
    dst[j] = '\0';
}

/* Implicitní konverze Int -> Double */
static void printNumericPromotion(int id)
{
    const char *fn = getCurrentFuncPrefix();
    printf("TYPE GF@$t1 GF@$op1\n");
    printf("TYPE GF@$t2 GF@$op2\n");
    printf("JUMPIFEQ $$%s$prom$%d$ok GF@$t1 GF@$t2\n", fn, id);
    printf("JUMPIFEQ $$%s$prom$%d$op1 GF@$t1 string@int\n", fn, id);
    printf("INT2FLOAT GF@$op2 GF@$op2\n");
    printf("JUMP $$%s$prom$%d$ok\n", fn, id);
    printf("LABEL $$%s$prom$%d$op1\n", fn, id);
    printf("INT2FLOAT GF@$op1 GF@$op1\n");
    printf("LABEL $$%s$prom$%d$ok\n", fn, id);
}

static bool isBuiltinFunction(String *name)
{
    return string_compare(name, "print") ||
           string_compare(name, "readLine") ||
           string_compare(name, "readInt") ||
           string_compare(name, "readDouble") ||
           string_compare(name, "toStr") ||
           string_compare(name, "toInt") ||
           string_compare(name, "strLength") ||
           string_compare(name, "substr") ||
           string_compare(name, "ord") ||
           string_compare(name, "chr");
    /* TODO (ROZŠÍŘENÍ):
- - BOOLTHEN: readBoolean
- - ALGEBDT:  readIntMaybe, readDoubleMaybe*/
}

static void printBuiltinFunction(Node *callNode)
{
    String *name = callNode->functionCall.name;
    const char *fn = getCurrentFuncPrefix();
    int id = labelCounter++;

    if (string_compare(name, "print"))
    {
        printf("POPS GF@$op1\n");
        printf("TYPE GF@$t1 GF@$op1\n");
        printf("JUMPIFEQ $$%s$print$%d$unit GF@$t1 string@nil\n", fn, id);
        printf("WRITE GF@$op1\n");
        printf("JUMP $$%s$print$%d$end\n", fn, id);
        printf("LABEL $$%s$print$%d$unit\n", fn, id);
        printf("WRITE string@()\n");
        printf("LABEL $$%s$print$%d$end\n", fn, id);
        printf("PUSHS nil@nil\n");
    }
    else if (string_compare(name, "readLine"))
    {
        printf("READ GF@$op1 string\n");
        printf("JUMPIFNEQ $$%s$rl$%d$ok GF@$op1 nil@nil\n", fn, id);
        printf("MOVE GF@$op1 string@\n");
        printf("LABEL $$%s$rl$%d$ok\n", fn, id);
        printf("PUSHS GF@$op1\n");
    }
    else if (string_compare(name, "readInt"))
    {
        printf("READ GF@$op1 int\n");
        printf("JUMPIFNEQ $$%s$ri$%d$ok GF@$op1 nil@nil\n", fn, id);
        printf("MOVE GF@$op1 int@0\n");
        printf("LABEL $$%s$ri$%d$ok\n", fn, id);
        printf("PUSHS GF@$op1\n");
    }
    else if (string_compare(name, "readDouble"))
    {
        printf("READ GF@$op1 float\n");
        printf("JUMPIFNEQ $$%s$rd$%d$ok GF@$op1 nil@nil\n", fn, id);
        printf("MOVE GF@$op1 float@0x0p+0\n");
        printf("LABEL $$%s$rd$%d$ok\n", fn, id);
        printf("PUSHS GF@$op1\n");
    }
    else if (string_compare(name, "toStr"))
    {
        printf("POPS GF@$op1\n");
        printf("TYPE GF@$t1 GF@$op1\n");
        printf("JUMPIFEQ $$%s$tostr$%d$int GF@$t1 string@int\n", fn, id);
        printf("JUMPIFEQ $$%s$tostr$%d$flt GF@$t1 string@float\n", fn, id);
        printf("JUMPIFEQ $$%s$tostr$%d$nil GF@$t1 string@nil\n", fn, id);
        printf("PUSHS GF@$op1\n");
        printf("JUMP $$%s$tostr$%d$end\n", fn, id);
        printf("LABEL $$%s$tostr$%d$int\n", fn, id);
        printf("INT2STR GF@$op1 GF@$op1\n");
        printf("PUSHS GF@$op1\n");
        printf("JUMP $$%s$tostr$%d$end\n", fn, id);
        printf("LABEL $$%s$tostr$%d$flt\n", fn, id);
        printf("FLOAT2STR GF@$op1 GF@$op1\n");
        printf("PUSHS GF@$op1\n");
        printf("JUMP $$%s$tostr$%d$end\n", fn, id);
        printf("LABEL $$%s$tostr$%d$nil\n", fn, id);
        printf("PUSHS string@()\n");
        printf("LABEL $$%s$tostr$%d$end\n", fn, id);
    }
    else if (string_compare(name, "toInt"))
    {
        printf("FLOAT2INTS\n");
    }
    else if (string_compare(name, "strLength"))
    {
        printf("POPS GF@$op1\n");
        printf("STRLEN GF@$op1 GF@$op1\n");
        printf("PUSHS GF@$op1\n");
    }
    else if (string_compare(name, "chr"))
    {
        printf("INT2CHARS\n");
    }
    else if (string_compare(name, "ord"))
    {
        printf("POPS GF@$op2\n");
        printf("POPS GF@$op1\n");
        printf("STRLEN GF@$t1 GF@$op1\n");
        printf("LT GF@$t2 GF@$op2 int@0\n");
        printf("JUMPIFEQ $$%s$ord$%d$inv GF@$t2 bool@true\n", fn, id);
        printf("LT GF@$t2 GF@$op2 GF@$t1\n");
        printf("JUMPIFEQ $$%s$ord$%d$inv GF@$t2 bool@false\n", fn, id);
        printf("STRI2INT GF@$op1 GF@$op1 GF@$op2\n");
        printf("PUSHS GF@$op1\n");
        printf("JUMP $$%s$ord$%d$end\n", fn, id);
        printf("LABEL $$%s$ord$%d$inv\n", fn, id);
        printf("PUSHS int@-1\n");
        printf("LABEL $$%s$ord$%d$end\n", fn, id);
    }
    else if (string_compare(name, "substr"))
    {
        printf("POPS GF@$op3\n");
        printf("POPS GF@$op2\n");
        printf("POPS GF@$op1\n");
        printf("STRLEN GF@$t1 GF@$op1\n");
        printf("LT GF@$t2 GF@$op2 int@0\n");
        printf("JUMPIFEQ $$%s$sub$%d$err GF@$t2 bool@true\n", fn, id);
        printf("LT GF@$t2 GF@$op3 int@0\n");
        printf("JUMPIFEQ $$%s$sub$%d$err GF@$t2 bool@true\n", fn, id);
        printf("GT GF@$t2 GF@$op2 GF@$op3\n");
        printf("JUMPIFEQ $$%s$sub$%d$err GF@$t2 bool@true\n", fn, id);
        printf("LT GF@$t2 GF@$op2 GF@$t1\n");
        printf("JUMPIFEQ $$%s$sub$%d$err GF@$t2 bool@false\n", fn, id);
        printf("GT GF@$t2 GF@$op3 GF@$t1\n");
        printf("JUMPIFEQ $$%s$sub$%d$err GF@$t2 bool@true\n", fn, id);
        printf("MOVE GF@$t1 string@\n");
        printf("LABEL $$%s$sub$%d$loop\n", fn, id);
        printf("JUMPIFEQ $$%s$sub$%d$done GF@$op2 GF@$op3\n", fn, id);
        printf("GETCHAR GF@$t2 GF@$op1 GF@$op2\n");
        printf("CONCAT GF@$t1 GF@$t1 GF@$t2\n");
        printf("ADD GF@$op2 GF@$op2 int@1\n");
        printf("JUMP $$%s$sub$%d$loop\n", fn, id);
        printf("LABEL $$%s$sub$%d$err\n", fn, id);
        printf("EXIT int@40\n");
        printf("LABEL $$%s$sub$%d$done\n", fn, id);
        printf("PUSHS GF@$t1\n");
    }
    /* TODO (ROZŠÍŘENÍ):
- - readBoolean(): READ GF@$op1 bool (při nil vrátí bool@false)
- - readIntMaybe() / readDoubleMaybe(): READ bez nahrazení nil nulou
     */
}

/*ukladání výrazu/příkazu do zásobníku*/

void PreOrderCollect(TStack *s, Node *root)
{
    if (root == NULL)
        return;

    // Vložíme uzel na zásobník
    pushNode(s, root);

    // rekurzivně navštívíme pravý a pak levý podstrom
    switch (root->type)
    {
    case VariableDeclaration:
        PreOrderCollect(s, root->variable.initializer);
        break;

    case Assignment:
        PreOrderCollect(s, root->assignment.value);
        break;

    case Return:
        PreOrderCollect(s, root->returnStatement.value);
        break;

    case ExpressionStatement:
        PreOrderCollect(s, root->expressionStatement.expression);
        break;

    case UnaryOperation:
        PreOrderCollect(s, root->unary.operand);
        break;

    case BinaryOperation:
        PreOrderCollect(s, root->binary.right);
        PreOrderCollect(s, root->binary.left);
        break;

    case FunctionCall:
        if (root->functionCall.arguments)
        {
            for (int i = (int)array_length(root->functionCall.arguments) - 1; i >= 0; i--)
            {
                PreOrderCollect(s, array_get(root->functionCall.arguments, i));
            }
        }
        break;

    case FieldAccess:
        /* TODO (VALMEM / ALGEBDT): přístup k členu výraz.id */
        PreOrderCollect(s, root->fieldAccess.object);
        break;

    case IndexAccess:
        /* TODO (LISTS): přístup k prvku seznamu list(index) */
        PreOrderCollect(s, root->indexAccess.index);
        PreOrderCollect(s, root->indexAccess.object);
        break;

    case ListLiteral:
        /* TODO (LISTS): prvky seznamu List(v1, v2, ...) od posledního k prvnímu */
        if (root->listLiteral.elements)
        {
            for (int i = (int)array_length(root->listLiteral.elements) - 1; i >= 0; i--)
            {
                PreOrderCollect(s, array_get(root->listLiteral.elements, i));
            }
        }
        break;

    case Lambda:
        /* TODO (LAMBDAS): anonymní funkce (parametry) */
        break;

    case Match:
        /* TODO (ALGEBDT): výraz subject match { case ... } */
        break;

    default:
        break;
    }
}

/*výpis hodnot ze zásobníku*/

static void PrintFromStack(TStack *s)
{
    const char *fn = getCurrentFuncPrefix();

    while (!IsEmpty(s))
    {
        Node *node = TopPtr(s)->node;
        Pop(s);
        if (!node)
            continue;

        int id = labelCounter++;

        switch (node->type)
        {
        case Literal:
        {
            const char *raw = node->literal.value ? node->literal.value->string : "";
            char numBuf[128];
            if (node->literal.type == Type_Int)
            {
                cleanNumericLiteral(raw, numBuf, sizeof(numBuf));
                printf("PUSHS int@%s\n", numBuf);
            }
            else if (node->literal.type == Type_Double)
            {
                cleanNumericLiteral(raw, numBuf, sizeof(numBuf));
                printf("PUSHS float@%a\n", strtod(numBuf, NULL));
            }
            else if (node->literal.type == Type_String)
            {
                printf("PUSHS ");
                printEscapedString(raw);
                printf("\n");
            }
            else if (node->literal.type == Type_Boolean)
            {
                /* TODO (BOOLTHEN)*/
                printf("PUSHS bool@%s\n", raw);
            }
            else
            {
                printf("PUSHS nil@nil\n");
            }
            break;
        }

        case VariableReference:
            printf("PUSHS LF@%s\n", node->variableReference.name->string);
            break;

        case UnaryOperation:
            if (node->unary.operator == TT_OP_Minus)
            {
                printf("POPS GF@$op1\n");
                printf("TYPE GF@$t1 GF@$op1\n");
                printf("JUMPIFEQ $$%s$un$%d$flt GF@$t1 string@float\n", fn, id);
                printf("SUB GF@$op1 int@0 GF@$op1\n");
                printf("JUMP $$%s$un$%d$end\n", fn, id);
                printf("LABEL $$%s$un$%d$flt\n", fn, id);
                printf("SUB GF@$op1 float@0x0p+0 GF@$op1\n");
                printf("LABEL $$%s$un$%d$end\n", fn, id);
                printf("PUSHS GF@$op1\n");
            }
            /* TODO (BOOLTHEN): unární negace TT_ExclamationMark ('!') -> printf("NOTS\n"); */
            break;

        case BinaryOperation:
        {
            printf("POPS GF@$op2\n");
            printf("POPS GF@$op1\n");
            TokenType op = node->binary.operator;

            if (op == TT_OP_Plus)
            {
                printf("TYPE GF@$t1 GF@$op1\n");
                printf("JUMPIFEQ $$%s$add$%d$str GF@$t1 string@string\n", fn, id);
                printNumericPromotion(id);
                printf("ADD GF@$op1 GF@$op1 GF@$op2\n");
                printf("JUMP $$%s$add$%d$end\n", fn, id);
                printf("LABEL $$%s$add$%d$str\n", fn, id);
                printf("CONCAT GF@$op1 GF@$op1 GF@$op2\n");
                printf("LABEL $$%s$add$%d$end\n", fn, id);
                printf("PUSHS GF@$op1\n");
            }
            else if (op == TT_OP_Minus)
            {
                printNumericPromotion(id);
                printf("SUB GF@$op1 GF@$op1 GF@$op2\n");
                printf("PUSHS GF@$op1\n");
            }
            else if (op == TT_OP_Star)
            {
                printNumericPromotion(id);
                printf("MUL GF@$op1 GF@$op1 GF@$op2\n");
                printf("PUSHS GF@$op1\n");
            }
            else if (op == TT_OP_Backslash)
            {
                printNumericPromotion(id);
                printf("TYPE GF@$t1 GF@$op1\n");
                printf("JUMPIFEQ $$%s$div$%d$flt GF@$t1 string@float\n", fn, id);
                printf("IDIV GF@$op1 GF@$op1 GF@$op2\n");
                printf("JUMP $$%s$div$%d$end\n", fn, id);
                printf("LABEL $$%s$div$%d$flt\n", fn, id);
                printf("DIV GF@$op1 GF@$op1 GF@$op2\n");
                printf("LABEL $$%s$div$%d$end\n", fn, id);
                printf("PUSHS GF@$op1\n");
            }
            /* TODO (BOOLTHEN):
- - Relační operátory (TT_OP_Lower, TT_OP_LowerEqual, TT_OP_Greater,
-   TT_OP_GreaterEqual, TT_OP_Equal, TT_OP_NotEqual) přímo ve výrazech
- - Zkratové vyhodnocování '&&' a '||'
             */
            /* TODO (LISTS):
- - Operátor '++' pro spojení dvou seznamů
             */
            break;
        }

        case FunctionCall:
            if (isBuiltinFunction(node->functionCall.name))
            {
                printBuiltinFunction(node);
            }
            else
            {
                printf("CREATEFRAME\n");
                printf("PUSHFRAME\n");
                printf("CALL $$%s\n", node->functionCall.name->string);
                printf("POPFRAME\n");
            }
            break;

        case VariableDeclaration:
            printf("POPS LF@%s\n", node->variable.name->string);
            printf("PUSHS nil@nil\n");
            break;

        case Assignment:
            printf("POPS LF@%s\n", node->assignment.name->string);
            printf("PUSHS nil@nil\n");
            break;

        case ExpressionStatement:
            break;

        case Return:
            if (!node->returnStatement.value)
            {
                printf("PUSHS nil@nil\n");
            }
            if (currentFunc && currentFunc->function.hasReturnType &&
                currentFunc->function.returnType == Type_Unit)
            {
                printf("POPS GF@$t1\n");
                printf("PUSHS nil@nil\n");
            }
            printf("RETURN\n");
            break;

        case FieldAccess:
            /* TODO (VALMEM / LISTS / ALGEBDT):
- - VALMEM:  .toString, .toInt, .floor, .length
- - LISTS:   .head, .tail, .toString
- - ALGEBDT: přístup k atributu datové třídy přes ARRAYGET
             */
            break;

        case IndexAccess:
            /* TODO (LISTS):
- - POPS index (GF@$op2), POPS pole (GF@$op1)
- - Kontrola 0 <= index < delka (jinak EXIT int@40)
- - ARRAYGET GF@$t1 GF@$op1 (index + 1) -> PUSHS GF@$t1
             */
            break;

        case ListLiteral:
            /* TODO (LISTS):
- - NEWARRAY GF@$op1 int@(count + 1)
- - ARRAYSET GF@$op1 int@0 int@count
- - POPS prvků od count po 1 do pole -> PUSHS GF@$op1
             */
            break;

        case Lambda:
            /* TODO (LAMBDAS):
- - Vygenerování unikátního návěští $$<fn>$lambda$<id>, přeskočení těla pomocí JUMP
- - PUSHS string@$$<fn>$lambda$<id> (reference na funkci)
             */
            break;

        case Match:
            /* TODO (ALGEBDT):
- - Postupné porovnání vzorů (literál, id: typ, konstruktor, _) a stráží
             */
            break;

        default:
            break;
        }
    }
}

/*vyhodnocení podmínky pro if*/

static void PrintRelationalCondition(TStack *s, Node *cond)
{
    if (!cond || cond->type != BinaryOperation)
        return;

    PreOrderCollect(s, cond->binary.left);
    PrintFromStack(s);

    PreOrderCollect(s, cond->binary.right);
    PrintFromStack(s);

    const char *fn = getCurrentFuncPrefix();
    int id = labelCounter++;
    TokenType op = cond->binary.operator;

    printf("POPS GF@$op2\n");
    printf("POPS GF@$op1\n");

    if (op == TT_OP_Lower || op == TT_OP_Greater ||
        op == TT_OP_LowerEqual || op == TT_OP_GreaterEqual)
    {
        printf("TYPE GF@$t1 GF@$op1\n");
        printf("JUMPIFEQ $$%s$rel$%d$ok GF@$t1 string@string\n", fn, id);
        printNumericPromotion(id);
        printf("LABEL $$%s$rel$%d$ok\n", fn, id);

        if (op == TT_OP_Lower)
        {
            printf("LT GF@$op1 GF@$op1 GF@$op2\n");
        }
        else if (op == TT_OP_Greater)
        {
            printf("GT GF@$op1 GF@$op1 GF@$op2\n");
        }
        else if (op == TT_OP_LowerEqual)
        {
            printf("GT GF@$op1 GF@$op1 GF@$op2\n");
            printf("NOT GF@$op1 GF@$op1\n");
        }
        else
        {
            printf("LT GF@$op1 GF@$op1 GF@$op2\n");
            printf("NOT GF@$op1 GF@$op1\n");
        }
        printf("PUSHS GF@$op1\n");
    }
    else if (op == TT_OP_Equal || op == TT_OP_NotEqual)
    {
        printf("TYPE GF@$t1 GF@$op1\n");
        printf("TYPE GF@$t2 GF@$op2\n");
        printf("JUMPIFEQ $$%s$eq$%d$ok GF@$t1 GF@$t2\n", fn, id);
        printNumericPromotion(id);
        printf("LABEL $$%s$eq$%d$ok\n", fn, id);

        printf("EQ GF@$op1 GF@$op1 GF@$op2\n");
        if (op == TT_OP_NotEqual)
        {
            printf("NOT GF@$op1 GF@$op1\n");
        }
        printf("PUSHS GF@$op1\n");
    }
}

/*deklarace lokálních proměnných*/

static void PreOrderDefvar(Node *root, Array *declared)
{
    if (!root)
        return;

    if (root->type == VariableDeclaration)
    {
        char *name = root->variable.name->string;
        bool exists = false;
        for (size_t i = 0; i < array_length(declared); i++)
        {
            if (string_compare(array_get(declared, i), name))
            {
                exists = true;
                break;
            }
        }
        if (!exists)
        {
            printf("DEFVAR LF@%s\n", name);
            array_append(declared, root->variable.name);
        }
    }
    else if (root->type == Scope && root->scope.statements)
    {
        for (size_t i = 0; i < array_length(root->scope.statements); i++)
        {
            PreOrderDefvar(array_get(root->scope.statements, i), declared);
        }
    }
    else if (root->type == If)
    {
        PreOrderDefvar(root->ifStatement.thenBody, declared);
        PreOrderDefvar(root->ifStatement.elseBody, declared);
    }
    else if (root->type == While)
    {
        PreOrderDefvar(root->whileStatement.body, declared);
    }
    else if (root->type == For)
    {
        /* TODO (CONTROL): deklarace řídicí proměnné cyklu for + průchod tělem */
        PreOrderDefvar(root->forStatement.body, declared);
    }
}

/*hlavní průchod pre-order*/

void PreOrderGenerate(TStack *s, Node *root)
{
    if (root == NULL)
        return;

    switch (root->type)
    {
    case Scope:
    {
        Array *stmts = root->scope.statements;
        if (!stmts || array_length(stmts) == 0)
        {
            if (currentFunc != NULL)
                printf("PUSHS nil@nil\n");
            return;
        }
        size_t count = array_length(stmts);
        for (size_t i = 0; i < count; i++)
        {
            PreOrderGenerate(s, array_get(stmts, i));
            if (currentFunc != NULL && i + 1 < count)
            {
                printf("POPS GF@$t1\n");
            }
        }
        break;
    }

    case FunctionDeclaration:
    {
        currentFunc = root;
        Array *declared = array_new(8);

        if (root->function.isMain)
        {
            printf("LABEL $$main\n");
            printf("CREATEFRAME\n");
            printf("PUSHFRAME\n");
        }
        else
        {
            printf("LABEL $$%s\n", root->function.name->string);
            Array *params = root->function.parameters;
            if (params)
            {
                for (int i = (int)array_length(params) - 1; i >= 0; i--)
                {
                    Parameter *p = array_get(params, i);
                    printf("DEFVAR LF@%s\n", p->name->string);
                    printf("POPS LF@%s\n", p->name->string);
                    array_append(declared, p->name);
                }
            }
        }

        PreOrderDefvar(root->function.body, declared);
        array_free(declared, NULL);

        PreOrderGenerate(s, root->function.body);

        if (root->function.hasReturnType && root->function.returnType == Type_Unit)
        {
            printf("POPS GF@$t1\n");
            printf("PUSHS nil@nil\n");
        }

        if (root->function.isMain)
        {
            printf("CLEARS\n");
            printf("POPFRAME\n");
            printf("EXIT int@0\n\n");
        }
        else
        {
            printf("RETURN\n\n");
        }
        currentFunc = NULL;
        break;
    }

    case If:
    {
        const char *fn = getCurrentFuncPrefix();
        int id = labelCounter++;

        // 1. Podmínka (v základním zadání jediný relační výraz)
        PrintRelationalCondition(s, root->ifStatement.condition);

        // 2. Skok na povinnou větev else při neplatnosti podmínky
        printf("PUSHS bool@false\n");
        printf("JUMPIFEQS $$%s$if$%d$else\n", fn, id);

        // 3. Povinný blok větve then
        PreOrderGenerate(s, root->ifStatement.thenBody);
        printf("POPS GF@$t1\n");
        printf("JUMP $$%s$if$%d$end\n", fn, id);

        // 4. Povinný blok větve else
        printf("LABEL $$%s$if$%d$else\n", fn, id);
        PreOrderGenerate(s, root->ifStatement.elseBody);
        printf("POPS GF@$t1\n");

        // 5. Konec podmíněného příkazu -> vrací () (Unit)
        printf("LABEL $$%s$if$%d$end\n", fn, id);
        printf("PUSHS nil@nil\n");
        break;
    }

    case While:
    {
        const char *fn = getCurrentFuncPrefix();
        int id = labelCounter++;

        printf("LABEL $$%s$while$%d\n", fn, id);

        PrintRelationalCondition(s, root->whileStatement.condition);

        printf("PUSHS bool@false\n");
        printf("JUMPIFEQS $$%s$while$%d$end\n", fn, id);

        PreOrderGenerate(s, root->whileStatement.body);
        printf("POPS GF@$t1\n");

        printf("JUMP $$%s$while$%d\n", fn, id);
        printf("LABEL $$%s$while$%d$end\n", fn, id);
        printf("PUSHS nil@nil\n");
        break;
    }

    case For:
    {
        /* TODO (CONTROL):
- 1. Vyhodnotit meze (from, to, step) přes PreOrderCollect + PrintFromStack
- 2. Pokud je step == 0 -> EXIT int@40
- 3. Smyčka s kontrolou stráží (guards) a průchodem těla (body)
- 4. Na konci PUSHS nil@nil
         */
        break;
    }

    case DataClassDeclaration:
    {
        /* TODO (ALGEBDT):
- - Vygenerovat konstruktorovou funkci LABEL $$<DataClassName>,
-   která vytvoří pole o velikosti (počet atributů + 1), na index 0
-   uloží jméno třídy a na indexy 1..N parametry, a vrátí pole na zásobníku.
         */
        break;
    }

    /* Statement nebo výraz -> PreOrderCollect uloží na zásobník a PrintFromStack vypíše */
    case VariableDeclaration:
    case Assignment:
    case Return:
    case ExpressionStatement:
    case BinaryOperation:
    case UnaryOperation:
    case FunctionCall:
    case Literal:
    case VariableReference:
    case FieldAccess:
    case IndexAccess:
    case ListLiteral:
    case Lambda:
    case Match:
        PreOrderCollect(s, root);
        PrintFromStack(s);
        break;

    default:
        break;
    }
}

bool generateCode(Program *program)
{
    if (!program)
        return false;

    printf(".IFJcode26\n");
    printf("DEFVAR GF@$op1\n");
    printf("DEFVAR GF@$op2\n");
    printf("DEFVAR GF@$op3\n");
    printf("DEFVAR GF@$t1\n");
    printf("DEFVAR GF@$t2\n");
    printf("JUMP $$main\n\n");

    TStack s;
    InitStack(&s);
    currentFunc = NULL;
    labelCounter = 0;

    PreOrderGenerate(&s, &program->globalScope);

    DisposeStack(&s);
    return true;
}