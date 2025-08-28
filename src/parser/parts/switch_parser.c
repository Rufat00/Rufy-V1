#include <stdlib.h>
#include <string.h>

#include "parser/parser.h"
#include "parser/statement_handler.h"
#include "parser/expression_handler.h"
#include "utils/utils.h"

ASTNode *parse_switch_statement(Parser *parser)
{
    Token switch_token = parser_advance(parser);

    parser_consume(parser, TOKEN_LEFT_PAREN, "Expected '(' after 'switch'.");
    ASTNode *expression = parse_expression(parser);
    parser_consume(parser, TOKEN_RIGHT_PAREN, "Expected ')' after switch expression.");
    parser_consume(parser, TOKEN_LEFT_BRACE, "Expected '{' after switch.");

    ASTNode **cases = NULL;
    int case_count = 0;
    ASTNode *default_case = NULL;

    while (!parser_check(parser, TOKEN_RIGHT_BRACE) && !parser_is_at_end(parser))
    {
        if (parser_match(parser, TOKEN_CASE))
        {
            ASTNode *case_clause = parse_case_clause(parser);
            cases = (ASTNode **)realloc(cases, sizeof(ASTNode *) * (case_count + 1));
            cases[case_count++] = case_clause;
        }
        else if (parser_match(parser, TOKEN_DEFAULT))
        {
            parser_consume(parser, TOKEN_COLON, "Expected ':' after case expression.");
            default_case = parse_block(parser);
        }
        else
        {
            (void)parser_advance(parser); /* skip invalid */
        }
    }

    parser_consume(parser, TOKEN_RIGHT_BRACE, "Expected '}' after switch body.");

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_SWITCH_STATEMENT;
    node->original_token = switch_token;
    node->switch_statement.expression = expression;
    node->switch_statement.cases = cases;
    node->switch_statement.case_count = case_count;
    node->switch_statement.default_case = default_case;
    return node;
}