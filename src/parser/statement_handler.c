#include <stdlib.h>
#include <string.h>

#include "parser/parser.h"
#include "parser/statement_handler.h"
#include "parser/expression_handler.h"
#include "parser/declaration_handler.h"
#include "utils/utils.h"

ASTNode *parse_statement(Parser *parser)
{
    Token current = parser_peek(parser);

    switch (current.type)
    {
    case TOKEN_IF:
        return parse_if_statement(parser);
    case TOKEN_WHILE:
        return parse_while_statement(parser);
    case TOKEN_FOR:
        return parse_for_statement(parser);
    case TOKEN_RETURN:
        return parse_return_statement(parser);
    case TOKEN_YIELD:
        return parse_yield_statement(parser);
    case TOKEN_LET:
        return parse_variable_declaration(parser);
    case TOKEN_CONST:
        return parse_variable_declaration(parser);
    case TOKEN_FN:
        return parse_function_declaration(parser);
    case TOKEN_CLASS:
        return parse_class_declaration(parser);
    case TOKEN_ENUM:
        return parse_enum_declaration(parser);
    case TOKEN_IMPORT:
        return parse_import_statement(parser);
    case TOKEN_BREAK:
        return parse_break_statement(parser);
    case TOKEN_CONTINUE:
        return parse_continue_statement(parser);
    case TOKEN_SWITCH:
        return parse_switch_statement(parser);
    case TOKEN_EXPORT:
        return parse_export_statement(parser);
    case TOKEN_LEFT_BRACE:
        return parse_block(parser);
    default:
        return parse_expression_statement(parser);
    }
}

extern ASTNode *parse_import_statement(Parser *parser);

extern ASTNode *parse_switch_statement(Parser *parser);

ASTNode *parse_block(Parser *parser)
{
    Token block_token = parser_consume(parser, TOKEN_LEFT_BRACE, "Expected '{' at beginning of block.");

    ASTNode **statements = NULL;
    int count = 0;

    while (!parser_is_at_end(parser) && parser_peek(parser).type != TOKEN_RIGHT_BRACE)
    {
        statements = (ASTNode **)realloc(statements, sizeof(ASTNode *) * (count + 1));
        statements[count++] = parse_statement(parser);
    }

    parser_consume(parser, TOKEN_RIGHT_BRACE, "Expected '}' after block.");

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_BLOCK_STATEMENT;
    node->original_token = block_token;
    node->block.statements = statements;
    node->block.statement_count = count;
    return node;
}

ASTNode *parse_if_statement(Parser *parser)
{
    Token if_token = parser_advance(parser);

    parser_consume(parser, TOKEN_LEFT_PAREN, "Expected '(' after 'if'.");
    ASTNode *condition = parse_expression(parser);
    parser_consume(parser, TOKEN_RIGHT_PAREN, "Expected ')' after if condition.");
    ASTNode *then_branch = parse_block(parser);

    ASTNode *else_branch = NULL;
    if (parser_match(parser, TOKEN_ELSE))
        else_branch = parse_block(parser);

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_IF_STATEMENT;
    node->original_token = if_token;
    node->if_statement.condition = condition;
    node->if_statement.then_branch = then_branch;
    node->if_statement.else_branch = else_branch;
    return node;
}

ASTNode *parse_case_clause(Parser *parser)
{
    Token original_token = parser_peek(parser);

    ASTNode *match_expr = parse_expression(parser);
    parser_consume(parser, TOKEN_COLON, "Expected ':' after case expression.");
    ASTNode *body = parse_block(parser);

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_CASE_CLAUSE;
    node->original_token = original_token;
    node->case_clause.match_expression = match_expr;
    node->case_clause.body = body;
    return node;
}

ASTNode *parse_while_statement(Parser *parser)
{
    Token original_token = parser_advance(parser);

    parser_consume(parser, TOKEN_LEFT_PAREN, "Expected '(' after 'while'.");
    ASTNode *condition = parse_expression(parser);
    parser_consume(parser, TOKEN_RIGHT_PAREN, "Expected ')' after while condition.");
    ASTNode *body = parse_block(parser);

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_WHILE_STATEMENT;
    node->original_token = original_token;
    node->while_statement.condition = condition;
    node->while_statement.body = body;
    return node;
}

ASTNode *parse_for_statement(Parser *parser)
{
    Token original_token = parser_advance(parser); // consume 'for'
    // Expect iterator variable
    Token var_token = parser_consume(parser, TOKEN_IDENTIFIER,
                                     "Expected loop variable after 'for'.");
    // Expect 'in'
    parser_consume(parser, TOKEN_IN, "Expected 'in' after loop variable.");
    // Parse the iterable expression
    ASTNode *iterable = parse_expression(parser);
    // Parse loop body (block)
    ASTNode *body = parse_block(parser);

    // Build AST node
    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_FOR_STATEMENT;
    node->original_token = original_token;
    node->for_statement.iterator_name = strndup(var_token.start, var_token.length);
    node->for_statement.iterable = iterable;
    node->for_statement.body = body;

    return node;
}

ASTNode *parse_export_statement(Parser *parser)
{
    Token original_token = parser_advance(parser);

    ASTNode *exported = parse_expression(parser);
    parser_consume(parser, TOKEN_SEMICOLON, "Expected ';' after export.");

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_EXPORT_DECLARATION;
    node->original_token = original_token;
    node->export_declaration.value = exported;
    return node;
}

ASTNode *parse_break_statement(Parser *parser)
{
    Token original_token = parser_advance(parser);
    parser_consume(parser, TOKEN_SEMICOLON, "Expected ';' after 'break'");

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_BREAK_STATEMENT;
    node->original_token = original_token;
    return node;
}

ASTNode *parse_continue_statement(Parser *parser)
{
    Token original_token = parser_advance(parser);
    parser_consume(parser, TOKEN_SEMICOLON, "Expected ';' after 'continue'");

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_CONTINUE_STATEMENT;
    node->original_token = original_token;
    return node;
}

ASTNode *parse_return_statement(Parser *parser)
{
    Token original_token = parser_advance(parser);

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_RETURN_STATEMENT;
    node->original_token = original_token;

    if (!parser_check(parser, TOKEN_SEMICOLON))
        node->return_statement.expression = parse_expression(parser);
    else
        node->return_statement.expression = NULL;

    parser_consume(parser, TOKEN_SEMICOLON, "Expected ';' after return value");
    return node;
}

ASTNode *parse_yield_statement(Parser *parser)
{
    Token original_token = parser_advance(parser);

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_YIELD_STATEMENT;
    node->original_token = original_token;

    if (!parser_check(parser, TOKEN_SEMICOLON))
        node->yield_statement.expression = parse_expression(parser);
    else
        node->yield_statement.expression = NULL;

    parser_consume(parser, TOKEN_SEMICOLON, "Expected ';' after return value");

    parser->yield_encountered = true;
    return node;
}

ASTNode *parse_expression_statement(Parser *parser)
{
    ASTNode *expr = parse_expression(parser);
    parser_consume(parser, TOKEN_SEMICOLON, "Expected ';' after expression");

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_EXPRESSION_STATEMENT;
    node->original_token = expr->original_token;
    node->expression_statement.expression = expr;
    return node;
}
