#ifndef LEXER_H
#define LEXER_H

#include "cursor.h"
#include "token.h"

/* Keyword mapping used by the lexer. */
typedef struct
{
    const char *text;
    TokenType type;
} Keyword;

/* Scan a single token from the current cursor position. */
Token lexer_next_token(Cursor *cursor);

/* Tokenize the full source buffer. Caller owns the returned array. */
Token *lexer_tokenize(const char *source, const char *path, int *out_token_count);

#endif /* LEXER_H */