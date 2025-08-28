#include <stdlib.h>
#include <string.h>

#include "parser/parser.h"
#include "parser/statement_handler.h"
#include "parser/expression_handler.h"
#include "utils/utils.h"

ASTNode *parse_function(Parser *parser, bool expect_name)
{
    Token name_token = {0};
    char *name_str = NULL;

    if (expect_name)
    {
        name_token = parser_consume(parser, TOKEN_IDENTIFIER, "Expected function name.");
        name_str = strndup(name_token.start, name_token.length);
    }

    parser_consume(parser, TOKEN_LEFT_PAREN, "Expected '(' after function name or 'fn'.");

    char **parameters = NULL;
    ASTNode **defaults = NULL;
    int param_count = 0;

    if (!parser_check(parser, TOKEN_RIGHT_PAREN))
    {
        do
        {
            Token param_token = parser_consume(parser, TOKEN_IDENTIFIER, "Expected parameter name.");

            parameters = realloc(parameters, sizeof(char *) * (param_count + 1));
            defaults = realloc(defaults, sizeof(ASTNode *) * (param_count + 1));

            parameters[param_count] = strndup(param_token.start, param_token.length);
            defaults[param_count] = NULL;

            // Default value syntax: name = expr
            if (parser_match(parser, TOKEN_ASSIGN))
            {
                defaults[param_count] = parse_expression(parser);
            }

            param_count++;
        } while (parser_match(parser, TOKEN_COMMA));
    }

    parser_consume(parser, TOKEN_RIGHT_PAREN, "Expected ')' after parameters.");

    ASTNode *body = parse_block(parser);
    bool is_generator = false;

    if (parser->yield_encountered)
    {
        is_generator = true;
        parser->yield_encountered = false;
    }

    ASTNode *node = malloc(sizeof(ASTNode));
    node->type = expect_name ? AST_NODE_FUNCTION_DECLARATION : AST_NODE_FUNCTION_EXPR;
    node->original_token = expect_name ? name_token : parser_previous(parser);
    node->function_declaration.name = name_str;
    node->function_declaration.parameters = parameters;
    node->function_declaration.defaults = defaults;
    node->function_declaration.param_count = param_count;
    node->function_declaration.body = body;
    node->function_declaration.is_generator = is_generator; // Will set later
    return node;
}
