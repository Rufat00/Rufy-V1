#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils/error_handler.h"
#include "parser/parser.h"
#include "parser/statement_handler.h"

/* -- token stream helpers -- */
bool parser_check(Parser *parser, TokenType type)
{
    return parser->tokens->type == type;
}

bool parser_match(Parser *parser, TokenType type)
{
    if (parser_check(parser, type))
    {
        (void)parser_advance(parser);
        return true;
    }
    return false;
}

Token parser_advance(Parser *parser)
{
    return *parser->tokens++;
}

Token parser_peek(Parser *parser)
{
    return *parser->tokens;
}

Token parser_previous(Parser *parser)
{
    return *(parser->tokens - 1);
}

bool parser_is_at_end(Parser *parser)
{
    return parser->tokens->type == TOKEN_EOF;
}

Token parser_consume(Parser *parser, TokenType type, const char *error_message)
{
    if (parser_check(parser, type))
        return parser_advance(parser);

    parser_error(*parser->tokens, error_message);
    Token error_token = *parser->tokens;
    error_token.type = TOKEN_ERROR;
    return error_token;
}

/* Centralized error reporting hooked to error_report(). */
void parser_error(Token token, const char *message)
{
    ErrorSite site;
    site.filename = token.path;
    site.source = token.file_source;
    site.source_len = token.file_source ? strlen(token.file_source) : 0u;

    /* If we have a source buffer, compute a best-effort column. */
    site.line = token.line > 0 ? token.line : 1;
    if (token.file_source && token.start)
    {
        size_t off = (size_t)(token.start - token.file_source);
        int col = 1;
        (void)error_compute_linecol(token.file_source, site.source_len, off, NULL, &col);
        site.column = col;
    }
    else
    {
        site.column = 1;
    }

    site.span = token.length > 0 ? token.length : 1;
    site.stage = ERR_STAGE_PARSER;
    site.type = ERR_TYPE_SYNTAX;

    (void)error_report(&site, "%s", message);
}

/* Entry point: program := statement* */
ASTNode *parse_program(Parser *parser)
{
    ASTNode **statements = NULL;
    int count = 0;
    int capacity = 0;

    while (!parser_is_at_end(parser))
    {
        ASTNode *stmt = parse_statement(parser);

        if (count >= capacity)
        {
            capacity = (capacity == 0) ? 8 : capacity * 2;
            statements = (ASTNode **)realloc(statements, (size_t)capacity * sizeof(*statements));
        }
        statements[count++] = stmt;
    }

    ASTNode *program = (ASTNode *)malloc(sizeof(*program));
    program->type = ASTProgram;
    program->program.statements = statements;
    program->program.count = count;
    program->original_token = parser_peek(parser);
    return program;
}