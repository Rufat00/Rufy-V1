#include <stdlib.h>
#include <string.h>

#include "parser/parser.h"
#include "parser/declaration_handler.h"
#include "parser/expression_handler.h"
#include "utils/utils.h"

extern ASTNode *parse_class_declaration(Parser *parser);

extern ASTNode *parse_enum_declaration(Parser *parser);

extern ASTNode *parse_function(Parser *parser, bool expect_name);

ASTNode *parse_function_declaration(Parser *parser)
{
    (void)parser_advance(parser); // 'fn'
    return parse_function(parser, true);
};

ASTNode *parse_variable_declaration(Parser *parser)
{
    bool is_constant = false;
    if (parser_peek(parser).type == TOKEN_CONST)
        is_constant = true;

    (void)parser_advance(parser); /* consume 'var' or 'static' */

    Token name_token = parser_consume(parser, TOKEN_IDENTIFIER, "Expected variable name.");

    ASTNode *initializer = NULL;
    if (parser_match(parser, TOKEN_ASSIGN))
        initializer = parse_expression(parser);

    parser_consume(parser, TOKEN_SEMICOLON, "Expected ';' after variable declaration.");

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_VARIABLE_DECLARATION;
    node->original_token = name_token;
    node->variable_declaration.name = strndup(name_token.start, name_token.length);
    node->variable_declaration.is_constant = is_constant;
    node->variable_declaration.initializer = initializer;
    return node;
}