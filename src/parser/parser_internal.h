/*
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor:  parser_internal.h - interní rozhraní syntaktického analyzátoru
 * Autor:   Daniel Nos (xnosda00)
 */

#ifndef _PARSER_INTERNAL_H_
#define _PARSER_INTERNAL_H_

#include "parser.h"

bool advance(Parser* parser);
bool parserShouldStop(Parser* parser);
bool reportSyntaxError(Parser* parser, char* message);
bool reportInternalError(Parser* parser, char* message);
bool recoverToNewline(Parser* parser);
String* copyTokenValue(Parser* parser, Token* token);

Node* node_new(Parser* parser, NodeType type);
Node* node_newOperator(Node* left, Node* right, TokenType operator);

void freeParameter(void* item);
void freeNodeItem(void* item);

bool parseType(Parser* parser, DataType* type);
Node* parseExpression(Parser* parser);
Node* parseCondition(Parser* parser);
Node* parseStatement(Parser* parser);
Node* parseFunction(Parser* parser, bool isMain);
Node* parseScope(Parser* parser);
Node* parseExpressionBody(Parser* parser);

#endif
