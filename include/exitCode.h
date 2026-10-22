#ifndef _EXITCODE_H_
#define _EXITCODE_H_

enum ExitCode {
    OK = 0,
    LexicalError,
    SyntaxError,

    UndefinedSymbol,
    RedeclarationOfSymbol,
    ArgumentError,
    TypeError,
    InvalidAssignment,

    GenericSemanticError = 10,

    InternalError = 99
};

#endif
