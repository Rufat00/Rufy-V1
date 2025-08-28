#include <stdlib.h>
#include <string.h>

#include "parser/parser.h"
#include "parser/statement_handler.h"
#include "parser/expression_handler.h"
#include "utils/utils.h"

ASTNode *parse_class_declaration(Parser *parser)
{
    (void)parser_advance(parser); // consume 'class'

    Token name_token = parser_consume(parser, TOKEN_IDENTIFIER, "Expected class name.");

    char *superclass_name = NULL;
    if (parser_match(parser, TOKEN_EXTENDS))
    {
        Token super_token = parser_consume(parser, TOKEN_IDENTIFIER, "Expected superclass name.");
        superclass_name = strndup(super_token.start, super_token.length);
    }

    parser_consume(parser, TOKEN_LEFT_BRACE, "Expected '{' before class body.");

    ClassMember *members = NULL;
    int member_count = 0;

    while (!parser_check(parser, TOKEN_RIGHT_BRACE) && !parser_is_at_end(parser))
    {
        bool is_public = false;
        bool is_static = false;

        if (parser_match(parser, TOKEN_PUBLIC))
            is_public = true;

        if (parser_match(parser, TOKEN_STATIC))
            is_static = true;

        Token member_name = parser_consume(parser, TOKEN_IDENTIFIER, "Expected member name.");
        char *name_str = strndup(member_name.start, member_name.length);

        // Decide if it's a field or method
        if (parser_match(parser, TOKEN_LEFT_PAREN))
        {
            // Method
            char **parameters = NULL;
            int param_count = 0;

            if (!parser_check(parser, TOKEN_RIGHT_PAREN))
            {
                do
                {
                    Token param_token = parser_consume(parser, TOKEN_IDENTIFIER, "Expected parameter name.");
                    parameters = realloc(parameters, sizeof(char *) * (param_count + 1));
                    parameters[param_count++] = strndup(param_token.start, param_token.length);
                } while (parser_match(parser, TOKEN_COMMA));
            }

            parser_consume(parser, TOKEN_RIGHT_PAREN, "Expected ')' after parameters.");
            ASTNode *body = parse_block(parser);

            members = realloc(members, sizeof(ClassMember) * (member_count + 1));
            members[member_count++] = (ClassMember){
                .is_public = is_public,
                .is_static = is_static,
                .is_field = false,
                .name = name_str,
                .parameters = parameters,
                .param_count = param_count,
                .body = body,
                .initializer = NULL};
        }
        else
        {
            // Field
            ASTNode *initializer = NULL;
            if (parser_match(parser, TOKEN_ASSIGN))
            {
                initializer = parse_expression(parser);
            }
            parser_consume(parser, TOKEN_SEMICOLON, "Expected ';' after field declaration.");

            members = realloc(members, sizeof(ClassMember) * (member_count + 1));
            members[member_count++] = (ClassMember){
                .is_public = is_public,
                .is_static = is_static,
                .is_field = true,
                .name = name_str,
                .initializer = initializer,
                .parameters = NULL,
                .param_count = 0,
                .body = NULL};
        }
    }

    parser_consume(parser, TOKEN_RIGHT_BRACE, "Expected '}' after class body.");

    ASTNode *node = malloc(sizeof(ASTNode));
    node->type = AST_NODE_CLASS_DECLARATION;
    node->original_token = name_token;
    node->class_declaration.name = strndup(name_token.start, name_token.length);
    node->class_declaration.superclass_name = superclass_name;
    node->class_declaration.members = members;
    node->class_declaration.member_count = member_count;

    return node;
}