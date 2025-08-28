#ifndef TOKEN_H
#define TOKEN_H

#include "token_type.h"

/* Lightweight view into the original source (no owned strings). */
typedef struct
{
    TokenType type;
    const char *start; /* pointer into source */
    int length;        /* bytes in lexeme */
    int line;          /* 1-based line number */
    const char *file_source;
    const char *path;
} Token;

#endif /* TOKEN_H */