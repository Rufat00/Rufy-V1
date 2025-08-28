#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>

#include "lexer/token_type.h"
#include "parser/ast.h"
#include "lexer/token.h"

/* Tracks parse state over a token stream */
typedef struct
{
    Token *tokens;

    bool yield_encountered;
} Parser;

/* Entry point */
ASTNode *parse_program(Parser *parser);

/* Token utilities */
bool parser_match(Parser *parser, TokenType type);
bool parser_check(Parser *parser, TokenType type);
Token parser_advance(Parser *parser);
Token parser_peek(Parser *parser);
Token parser_previous(Parser *parser);
bool parser_is_at_end(Parser *parser);
Token parser_consume(Parser *parser, TokenType type, const char *error_message);
void parser_error(Token token, const char *message);

#endif /* PARSER_H */