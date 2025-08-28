#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "lexer/token_type.h"
#include "lexer/lexer.h"
#include "lexer/cursor.h"
#include "lexer/token.h"
#include "utils/utils.h"

static Keyword keywords[] = {
    {"as", TOKEN_AS}, {"break", TOKEN_BREAK}, {"case", TOKEN_CASE}, {"class", TOKEN_CLASS}, {"continue", TOKEN_CONTINUE}, {"default", TOKEN_DEFAULT}, {"else", TOKEN_ELSE}, {"enum", TOKEN_ENUM}, {"export", TOKEN_EXPORT}, {"extends", TOKEN_EXTENDS}, {"false", TOKEN_FALSE}, {"fn", TOKEN_FN}, {"for", TOKEN_FOR}, {"from", TOKEN_FROM}, {"if", TOKEN_IF}, {"import", TOKEN_IMPORT}, {"in", TOKEN_IN}, {"match", TOKEN_MATCH}, {"none", TOKEN_NONE}, {"null", TOKEN_NULL}, {"pub", TOKEN_PUBLIC}, {"static", TOKEN_STATIC}, {"return", TOKEN_RETURN}, {"yield", TOKEN_YIELD}, {"switch", TOKEN_SWITCH}, {"self", TOKEN_SELF}, {"true", TOKEN_TRUE}, {"let", TOKEN_LET}, {"while", TOKEN_WHILE}, {"const", TOKEN_CONST}};

static Token make_token(Cursor *cursor, TokenType type)
{
    Token token;
    token.type = type;
    token.start = cursor->start;
    token.length = (int)(cursor->current - cursor->start);
    token.line = cursor->line;
    token.file_source = NULL;
    token.path = NULL;
    return token;
}

static Token make_error_token(Cursor *cursor)
{
    return make_token(cursor, TOKEN_ERROR);
}

static Token grab_string(Cursor *cursor)
{
    cursor_mark_start(cursor);

    while (!cursor_is_at_end(cursor) && cursor_peek(cursor) != '"')
    {
        (void)cursor_advance(cursor);
    }

    if (cursor_is_at_end(cursor))
        return make_error_token(cursor);

    Token token = make_token(cursor, TOKEN_STRING);
    (void)cursor_advance(cursor); /* consume closing '"' */
    return token;
}

static Token grab_number(Cursor *cursor)
{
    while (is_digit(cursor_peek(cursor)))
        (void)cursor_advance(cursor);

    if (cursor_peek(cursor) == '.' && is_digit(*(cursor->current + 1)))
    {
        (void)cursor_advance(cursor); /* consume '.' */
        while (is_digit(cursor_peek(cursor)))
            (void)cursor_advance(cursor);
    }

    return make_token(cursor, TOKEN_NUMBER);
}

static Token grab_identifier_or_keyword(Cursor *cursor)
{
    while (is_alpha(cursor_peek(cursor)) || is_digit(cursor_peek(cursor)))
        (void)cursor_advance(cursor);

    int length = (int)(cursor->current - cursor->start);
    char *buffer = (char *)malloc((size_t)length + 1u);
    if (!buffer)
        return make_error_token(cursor);

    memcpy(buffer, cursor->start, (size_t)length);
    buffer[length] = '\0';

    TokenType type = TOKEN_IDENTIFIER;
    for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); ++i)
    {
        if (strcmp(buffer, keywords[i].text) == 0)
        {
            type = keywords[i].type;
            break;
        }
    }

    free(buffer);
    return make_token(cursor, type);
}

Token lexer_next_token(Cursor *cursor)
{
    for (;;)
    {
        /* skip line comments */
        if (cursor_peek(cursor) == '/' && *(cursor->current + 1) == '/')
        {
            while (!cursor_is_at_end(cursor) && cursor_peek(cursor) != '\n')
                (void)cursor_advance(cursor);
        }

        /* skip whitespace */
        if (isspace(cursor_peek(cursor)))
        {
            (void)cursor_advance(cursor);
            continue;
        }
        break;
    }

    if (cursor_is_at_end(cursor))
        return make_token(cursor, TOKEN_EOF);

    cursor_mark_start(cursor);
    char c = cursor_advance(cursor);

    switch (c)
    {
    case '(':
        return make_token(cursor, TOKEN_LEFT_PAREN);
    case ')':
        return make_token(cursor, TOKEN_RIGHT_PAREN);
    case '{':
        return make_token(cursor, TOKEN_LEFT_BRACE);
    case '}':
        return make_token(cursor, TOKEN_RIGHT_BRACE);
    case '[':
        return make_token(cursor, TOKEN_LEFT_BRACKET);
    case ']':
        return make_token(cursor, TOKEN_RIGHT_BRACKET);
    case ',':
        return make_token(cursor, TOKEN_COMMA);
    case ';':
        return make_token(cursor, TOKEN_SEMICOLON);
    case ':':
        return make_token(cursor, TOKEN_COLON);

    case '.':
        if (cursor_match(cursor, '.') && cursor_match(cursor, '.'))
            return make_token(cursor, TOKEN_ELLIPSIS);
        return make_token(cursor, TOKEN_DOT);

    case '+':
        if (cursor_match(cursor, '='))
            return make_token(cursor, TOKEN_EQUAL_PLUS);
        return make_token(cursor, TOKEN_PLUS);

    case '-':
        if (cursor_match(cursor, '>'))
            return make_token(cursor, TOKEN_ARROW);
        if (cursor_match(cursor, '='))
            return make_token(cursor, TOKEN_EQUAL_MINUS);
        return make_token(cursor, TOKEN_MINUS);

    case '*':
        if (cursor_match(cursor, '*'))
            return make_token(cursor, TOKEN_STAR_STAR);
        if (cursor_match(cursor, '='))
            return make_token(cursor, TOKEN_EQUAL_STAR);
        return make_token(cursor, TOKEN_STAR);

    case '/':
        if (cursor_match(cursor, '='))
            return make_token(cursor, TOKEN_EQUAL_SLASH);
        return make_token(cursor, TOKEN_SLASH);

    case '%':
        return make_token(cursor, TOKEN_PERCENT);

    case '=':
        if (cursor_match(cursor, '='))
            return make_token(cursor, TOKEN_EQUAL);
        return make_token(cursor, TOKEN_ASSIGN);

    case '!':
        if (cursor_match(cursor, '='))
            return make_token(cursor, TOKEN_NOT_EQUAL);
        return make_token(cursor, TOKEN_NOT);

    case '<':
        if (cursor_match(cursor, '<'))
            return make_token(cursor, TOKEN_SHIFT_LEFT);
        if (cursor_match(cursor, '='))
            return make_token(cursor, TOKEN_LESS_EQUAL);
        return make_token(cursor, TOKEN_LESS);

    case '>':
        if (cursor_match(cursor, '>'))
            return make_token(cursor, TOKEN_SHIFT_RIGHT);
        if (cursor_match(cursor, '='))
            return make_token(cursor, TOKEN_GREATER_EQUAL);
        return make_token(cursor, TOKEN_GREATER);

    case '&':
        if (cursor_match(cursor, '&'))
            return make_token(cursor, TOKEN_AND);
        return make_token(cursor, TOKEN_BIT_AND);

    case '|':
        if (cursor_match(cursor, '|'))
            return make_token(cursor, TOKEN_OR);
        return make_token(cursor, TOKEN_BIT_OR);

    case '^':
        return make_token(cursor, TOKEN_BIT_XOR);
    case '~':
        return make_token(cursor, TOKEN_BIT_NOT);

    case '?':
        if (cursor_match(cursor, '?'))
            return make_token(cursor, TOKEN_NULLISH_COALESCE);
        return make_token(cursor, TOKEN_QUESTION);

    case '"':
        return grab_string(cursor);

    default:
        if (is_alpha(c))
            return grab_identifier_or_keyword(cursor);
        if (is_digit(c))
            return grab_number(cursor);
        return make_error_token(cursor);
    }
}

Token *lexer_tokenize(const char *source, const char *path, int *out_token_count)
{
    Cursor cursor;
    cursor_init(&cursor, source);

    int capacity = 64;
    int count = 0;
    Token *tokens = (Token *)malloc((size_t)capacity * sizeof(*tokens));
    if (!tokens)
        return NULL;

    for (;;)
    {
        if (count >= capacity)
        {
            capacity *= 2;
            Token *grown = (Token *)realloc(tokens, (size_t)capacity * sizeof(*tokens));
            if (!grown)
            {
                free(tokens);
                return NULL;
            }
            tokens = grown;
        }

        Token token = lexer_next_token(&cursor);
        token.path = path;          /* for diagnostics */
        token.file_source = source; /* for code frames */
        tokens[count++] = token;

        if (token.type == TOKEN_EOF || token.type == TOKEN_ERROR)
            break;
    }

    if (out_token_count)
        *out_token_count = count;
    return tokens;
}