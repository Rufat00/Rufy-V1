#include <stdlib.h>
#include <string.h>

#include "parser/parser.h"
#include "parser/statement_handler.h"
#include "parser/expression_handler.h"
#include "utils/utils.h"

ASTNode *parse_enum_declaration(Parser *parser)
{
    Token enum_token = parser_advance(parser); // consume 'enum'
    Token name_token = parser_consume(parser, TOKEN_IDENTIFIER, "Expected enum name.");
    parser_consume(parser, TOKEN_LEFT_BRACE, "Expected '{' after enum name.");

    int variant_count = 0;
    char **variant_names = NULL;
    char ***variant_fields = NULL;
    int *variant_field_counts = NULL;

    while (!parser_check(parser, TOKEN_RIGHT_BRACE) && !parser_is_at_end(parser))
    {
        Token variant_token = parser_consume(parser, TOKEN_IDENTIFIER, "Expected variant name.");
        variant_names = realloc(variant_names, sizeof(char *) * (variant_count + 1));
        variant_names[variant_count] = strndup(variant_token.start, variant_token.length);

        char **fields = NULL;
        int field_count = 0;
        if (parser_match(parser, TOKEN_LEFT_PAREN))
        {
            do
            {
                Token field_token = parser_consume(parser, TOKEN_IDENTIFIER, "Expected field name.");
                fields = realloc(fields, sizeof(char *) * (field_count + 1));
                fields[field_count++] = strndup(field_token.start, field_token.length);
            } while (parser_match(parser, TOKEN_COMMA));
            parser_consume(parser, TOKEN_RIGHT_PAREN, "Expected ')' after variant fields.");
        }
        variant_fields = realloc(variant_fields, sizeof(char **) * (variant_count + 1));
        variant_field_counts = realloc(variant_field_counts, sizeof(int) * (variant_count + 1));
        variant_fields[variant_count] = fields;
        variant_field_counts[variant_count] = field_count;
        variant_count++;

        parser_match(parser, TOKEN_COMMA); // optional comma
    }

    parser_consume(parser, TOKEN_RIGHT_BRACE, "Expected '}' after enum variants.");

    ASTNode *node = malloc(sizeof(ASTNode));
    node->type = AST_NODE_ENUM_DECLARATION;
    node->original_token = enum_token;
    node->enum_declaration.name = strndup(name_token.start, name_token.length);
    node->enum_declaration.variants = malloc(sizeof(*node->enum_declaration.variants) * variant_count);
    node->enum_declaration.variant_count = variant_count;

    for (int i = 0; i < variant_count; i++)
    {
        node->enum_declaration.variants[i].name = variant_names[i];
        node->enum_declaration.variants[i].field_names = variant_fields[i];
        node->enum_declaration.variants[i].field_count = variant_field_counts[i];
    }

    free(variant_names);
    free(variant_fields);
    free(variant_field_counts);

    return node;
}