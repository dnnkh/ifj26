#ifndef _PARSER_INTERNAL_H_
#define _PARSER_INTERNAL_H_

#include "parser.h"

bool advance(Parser *parser);
bool reportSyntaxError(Parser *parser, char *message);
bool reportInternalError(Parser *parser, char *message);
bool recoverToNewline(Parser *parser);

void freeParameter(void *item);

Node *parseFunction(Parser *parser, bool isMain);
Node *parseScope(Parser *parser);
Node *parseExpression(Parser *parser);

#endif
