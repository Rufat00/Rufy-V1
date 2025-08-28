#include <stdlib.h>
#include <string.h>

#include "parser/parser.h"
#include "parser/statement_handler.h"
#include "parser/expression_handler.h"
#include "utils/utils.h"

ASTNode *parse_import_statement(Parser *parser)
{
    Token import_token = parser_advance(parser);

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_IMPORT_DECLARATION;
    node->original_token = import_token;
    node->import_declaration.names = NULL;
    node->import_declaration.aliases = NULL;
    node->import_declaration.name_count = 0;
    node->import_declaration.default_name = NULL;
    node->import_declaration.is_side_effect_only = false;
    node->import_declaration.module_path = NULL;

    /* import "path"; */
    if (parser_check(parser, TOKEN_STRING))
    {
        Token str = parser_advance(parser);
        node->import_declaration.is_side_effect_only = true;
        node->import_declaration.module_path = strndup(str.start, str.length);
        parser_consume(parser, TOKEN_SEMICOLON, "Expected ';' after import statement");
        return node;
    }

    /* import defaultExport [, { ... }] from "module"; */
    if (parser_check(parser, TOKEN_IDENTIFIER))
    {
        Token default_token = parser_advance(parser);
        node->import_declaration.default_name = strndup(default_token.start, default_token.length);

        if (parser_match(parser, TOKEN_COMMA))
        {
            parser_consume(parser, TOKEN_LEFT_BRACE, "Expected '{' in import statement");

            node->import_declaration.names = (char **)malloc(sizeof(char *) * 16);
            node->import_declaration.aliases = (char **)malloc(sizeof(char *) * 16);

            while (!parser_check(parser, TOKEN_RIGHT_BRACE))
            {
                Token name_tok = parser_consume(parser, TOKEN_IDENTIFIER, "Expected identifier");
                char *name = strndup(name_tok.start, name_tok.length);
                char *alias = NULL;

                if (parser_match(parser, TOKEN_AS))
                {
                    Token alias_tok = parser_consume(parser, TOKEN_IDENTIFIER, "Expected alias name");
                    alias = strndup(alias_tok.start, alias_tok.length);
                }

                node->import_declaration.names[node->import_declaration.name_count] = name;
                node->import_declaration.aliases[node->import_declaration.name_count] = alias;
                node->import_declaration.name_count++;

                if (!parser_match(parser, TOKEN_COMMA))
                    break;
            }

            parser_consume(parser, TOKEN_RIGHT_BRACE, "Expected '}' in import statement");
        }

        parser_consume(parser, TOKEN_FROM, "Expected 'from' in import statement");
        Token module_token = parser_consume(parser, TOKEN_STRING, "Expected module path");
        node->import_declaration.module_path = strndup(module_token.start, module_token.length);
        parser_consume(parser, TOKEN_SEMICOLON, "Expected ';' after import statement");
        return node;
    }

    /* import { a, b as x } from "module"; */
    if (parser_match(parser, TOKEN_LEFT_BRACE))
    {
        node->import_declaration.names = (char **)malloc(sizeof(char *) * 16);
        node->import_declaration.aliases = (char **)malloc(sizeof(char *) * 16);

        while (!parser_check(parser, TOKEN_RIGHT_BRACE))
        {
            Token name_tok = parser_consume(parser, TOKEN_IDENTIFIER, "Expected identifier");
            char *name = strndup(name_tok.start, name_tok.length);
            char *alias = NULL;

            if (parser_match(parser, TOKEN_AS))
            {
                Token alias_tok = parser_consume(parser, TOKEN_IDENTIFIER, "Expected alias name");
                alias = strndup(alias_tok.start, alias_tok.length);
            }

            node->import_declaration.names[node->import_declaration.name_count] = name;
            node->import_declaration.aliases[node->import_declaration.name_count] = alias;
            node->import_declaration.name_count++;

            if (!parser_match(parser, TOKEN_COMMA))
                break;
        }

        parser_consume(parser, TOKEN_RIGHT_BRACE, "Expected '}' in import statement");
        parser_consume(parser, TOKEN_FROM, "Expected 'from' in import statement");
        Token module_token = parser_consume(parser, TOKEN_STRING, "Expected module path");
        node->import_declaration.module_path = strndup(module_token.start, module_token.length);
        parser_consume(parser, TOKEN_SEMICOLON, "Expected ';' after import statement");
        return node;
    }

    parser_error(import_token, "Invalid import statement.");
    return NULL;
}