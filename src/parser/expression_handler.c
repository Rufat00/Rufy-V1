#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils/error_handler.h"
#include "parser/expression_handler.h"
#include "utils/utils.h"

/* Map operator token -> OperatorType with location-aware error reporting. */
static OperatorType operator_from_token(Token op)
{
    switch (op.type)
    {
    case TOKEN_PLUS:
        return OPERATOR_ADD;
    case TOKEN_MINUS:
        return OPERATOR_SUB;
    case TOKEN_STAR:
        return OPERATOR_MUL;
    case TOKEN_SLASH:
        return OPERATOR_DIV;
    case TOKEN_PERCENT:
        return OPERATOR_MOD;
    case TOKEN_EQUAL:
        return OPERATOR_EQUAL;
    case TOKEN_NOT_EQUAL:
        return OPERATOR_NOT_EQUAL;
    case TOKEN_LESS:
        return OPERATOR_LESS;
    case TOKEN_LESS_EQUAL:
        return OPERATOR_LESS_EQUAL;
    case TOKEN_GREATER:
        return OPERATOR_GREATER;
    case TOKEN_GREATER_EQUAL:
        return OPERATOR_GREATER_EQUAL;
    case TOKEN_AND:
        return OPERATOR_AND;
    case TOKEN_OR:
        return OPERATOR_OR;
    case TOKEN_ASSIGN:
        return OPERATOR_ASSIGN;
    case TOKEN_EQUAL_PLUS:
        return OPERATOR_PLUS_ASSIGN;
    case TOKEN_EQUAL_MINUS:
        return OPERATOR_MINUS_ASSIGN;
    case TOKEN_EQUAL_STAR:
        return OPERATOR_MUL_ASSIGN;
    case TOKEN_EQUAL_SLASH:
        return OPERATOR_DIV_ASSIGN;
    case TOKEN_NOT:
        return OPERATOR_NOT;
    case TOKEN_BIT_AND:
        return OPERATOR_BIT_AND;
    case TOKEN_BIT_OR:
        return OPERATOR_BIT_OR;
    case TOKEN_BIT_XOR:
        return OPERATOR_BIT_XOR;
    case TOKEN_SHIFT_LEFT:
        return OPERATOR_SHIFT_LEFT;
    case TOKEN_SHIFT_RIGHT:
        return OPERATOR_SHIFT_RIGHT;
    case TOKEN_NULLISH_COALESCE:
        return OPERATOR_NULLISH_COALESCE;
    default:
    {
        parser_error(op, "Unknown operator token");
        return OPERATOR_ADD; /* fallback to keep compiler happy */
    }
    }
}

extern ASTNode *parse_function(Parser *parser, bool expect_name);

ASTNode *parse_expression(Parser *parser)
{
    return parse_assignment(parser);
}

ASTNode *parse_assignment(Parser *parser)
{
    ASTNode *left = parse_logical_or(parser);

    if (is_assignment_operator(parser_peek(parser).type))
    {
        Token op = parser_advance(parser);
        ASTNode *value = parse_assignment(parser); /* right-associative */

        ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
        node->type = AST_NODE_ASSIGNMENT_EXPR;
        node->original_token = op;
        node->assignment_expr.target = left;
        node->assignment_expr.value = value;
        node->assignment_expr.operator_type = operator_from_token(op);
        return node;
    }

    return left;
}

ASTNode *parse_logical_or(Parser *parser)
{
    ASTNode *left = parse_logical_and(parser);

    while (parser_match(parser, TOKEN_OR))
    {
        Token op = parser_previous(parser);
        ASTNode *right = parse_logical_and(parser);

        ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
        node->type = AST_NODE_LOGICAL_EXPR;
        node->original_token = op;
        node->logical_expr.left = left;
        node->logical_expr.right = right;
        node->logical_expr.operator_type = OPERATOR_OR;
        left = node;
    }

    return left;
}

ASTNode *parse_logical_and(Parser *parser)
{
    ASTNode *left = parse_equality(parser);

    while (parser_match(parser, TOKEN_AND))
    {
        Token op = parser_previous(parser);
        ASTNode *right = parse_equality(parser);

        ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
        node->type = AST_NODE_LOGICAL_EXPR;
        node->original_token = op;
        node->logical_expr.left = left;
        node->logical_expr.right = right;
        node->logical_expr.operator_type = OPERATOR_AND;
        left = node;
    }

    return left;
}

ASTNode *parse_equality(Parser *parser)
{
    ASTNode *left = parse_comparison(parser);

    while (parser_match(parser, TOKEN_EQUAL) || parser_match(parser, TOKEN_NOT_EQUAL))
    {
        Token op = parser_previous(parser);
        ASTNode *right = parse_comparison(parser);

        ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
        node->type = AST_NODE_BINARY_EXPR;
        node->original_token = op;
        node->binary_expr.left = left;
        node->binary_expr.right = right;
        node->binary_expr.operator_type = operator_from_token(op);
        left = node;
    }

    return left;
}

ASTNode *parse_comparison(Parser *parser)
{
    ASTNode *left = parse_term(parser);

    while (parser_match(parser, TOKEN_GREATER) || parser_match(parser, TOKEN_GREATER_EQUAL) ||
           parser_match(parser, TOKEN_LESS) || parser_match(parser, TOKEN_LESS_EQUAL))
    {
        Token op = parser_previous(parser);
        ASTNode *right = parse_term(parser);

        ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
        node->type = AST_NODE_BINARY_EXPR;
        node->original_token = op;
        node->binary_expr.left = left;
        node->binary_expr.right = right;
        node->binary_expr.operator_type = operator_from_token(op);
        left = node;
    }

    return left;
}

ASTNode *parse_term(Parser *parser)
{
    ASTNode *left = parse_factor(parser);

    while (parser_match(parser, TOKEN_PLUS) || parser_match(parser, TOKEN_MINUS))
    {
        Token op = parser_previous(parser);
        ASTNode *right = parse_factor(parser);

        ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
        node->type = AST_NODE_BINARY_EXPR;
        node->original_token = op;
        node->binary_expr.left = left;
        node->binary_expr.right = right;
        node->binary_expr.operator_type = operator_from_token(op);
        left = node;
    }

    return left;
}

ASTNode *parse_factor(Parser *parser)
{
    ASTNode *left = parse_unary(parser);

    while (parser_match(parser, TOKEN_STAR) || parser_match(parser, TOKEN_SLASH) || parser_match(parser, TOKEN_PERCENT))
    {
        Token op = parser_previous(parser);
        ASTNode *right = parse_unary(parser);

        ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
        node->type = AST_NODE_BINARY_EXPR;
        node->original_token = op;
        node->binary_expr.left = left;
        node->binary_expr.right = right;
        node->binary_expr.operator_type = operator_from_token(op);
        left = node;
    }

    return left;
}

ASTNode *parse_unary(Parser *parser)
{
    if (parser_match(parser, TOKEN_NOT) || parser_match(parser, TOKEN_MINUS) || parser_match(parser, TOKEN_BIT_NOT))
    {
        Token op = parser_previous(parser);
        ASTNode *operand = parse_unary(parser);

        ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
        node->type = AST_NODE_UNARY_EXPR;
        node->original_token = op;
        node->unary_expr.operand = operand;
        node->unary_expr.operator_type = operator_from_token(op);
        return node;
    }

    return parse_call(parser);
}

ASTNode *parse_call(Parser *parser)
{
    ASTNode *callee = parse_primary(parser);

    for (;;)
    {
        if (parser_match(parser, TOKEN_LEFT_PAREN))
        {
            Token paren = parser_previous(parser);

            ASTNode **arguments = NULL;
            int arg_count = 0;

            if (!parser_check(parser, TOKEN_RIGHT_PAREN))
            {
                do
                {
                    ASTNode *arg = parse_expression(parser);
                    arguments = (ASTNode **)realloc(arguments, sizeof(ASTNode *) * (arg_count + 1));
                    arguments[arg_count++] = arg;
                } while (parser_match(parser, TOKEN_COMMA));
            }

            parser_consume(parser, TOKEN_RIGHT_PAREN, "Expected ')' after arguments.");

            ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
            node->type = AST_NODE_CALL_EXPR;
            node->original_token = paren;
            node->call_expr.callee = callee;
            node->call_expr.arguments = arguments;
            node->call_expr.argument_count = arg_count;
            callee = node;
        }
        else if (parser_match(parser, TOKEN_DOT))
        {
            Token dot = parser_previous(parser);
            Token name = parser_consume(parser, TOKEN_IDENTIFIER, "Expected property name after '.'");

            ASTNode *property = (ASTNode *)malloc(sizeof(ASTNode));
            property->type = AST_NODE_LITERAL;
            property->original_token = name;
            property->literal.kind = LITERAL_STRING;
            property->literal.string_value = strndup(name.start, name.length);

            ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
            node->type = AST_NODE_MEMBER_EXPR;
            node->original_token = dot;
            node->member_expr.object = callee;
            node->member_expr.property = property;
            node->member_expr.computed = false;

            callee = node;
        }
        else if (parser_match(parser, TOKEN_LEFT_BRACKET))
        {
            Token lbracket = parser_previous(parser);
            ASTNode *index = parse_expression(parser);
            parser_consume(parser, TOKEN_RIGHT_BRACKET, "Expected ']' after property access");

            ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
            node->type = AST_NODE_MEMBER_EXPR;
            node->original_token = lbracket;
            node->member_expr.object = callee;
            node->member_expr.property = index;
            node->member_expr.computed = true;

            callee = node;
        }
        else
        {
            break;
        }
    }

    return callee;
}

ASTNode *parse_primary(Parser *parser)
{
    Token token = parser_peek(parser);

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->original_token = token;

    switch (token.type)
    {
    case TOKEN_NUMBER:
        parser_advance(parser);
        node->type = AST_NODE_LITERAL;
        node->literal.kind = LITERAL_NUMBER;
        node->literal.number_value = atof(token.start);
        return node;

    case TOKEN_STRING:
        parser_advance(parser);
        node->type = AST_NODE_LITERAL;
        node->literal.kind = LITERAL_STRING;
        node->literal.string_value = strndup(token.start, token.length);
        return node;

    case TOKEN_TRUE:
    case TOKEN_FALSE:
        parser_advance(parser);
        node->type = AST_NODE_LITERAL;
        node->literal.kind = LITERAL_BOOL;
        node->literal.bool_value = (token.type == TOKEN_TRUE);
        return node;

    case TOKEN_NULL:
        parser_advance(parser);
        node->type = AST_NODE_LITERAL;
        node->literal.kind = LITERAL_NULL;
        return node;

    case TOKEN_SELF:
        parser_advance(parser);
        node->type = AST_NODE_IDENTIFIER;
        node->identifier.name = strndup(token.start, token.length);
        return node;

    case TOKEN_IDENTIFIER:
        parser_advance(parser);
        node->type = AST_NODE_IDENTIFIER;
        node->identifier.name = strndup(token.start, token.length);
        return node;

    case TOKEN_FN:
        (void)parser_advance(parser); // 'fn'
        return parse_function(parser, false);

    case TOKEN_LEFT_BRACKET:
        return parse_array_expression(parser);

    case TOKEN_LEFT_BRACE:
        return parse_object_expression(parser);

    case TOKEN_LEFT_PAREN:
    {
        parser_advance(parser);
        ASTNode *expr = parse_expression(parser);
        parser_consume(parser, TOKEN_RIGHT_PAREN, "Expected ')' after expression.");
        return expr;
    }

    default:
        parser_error(token, "Unexpected token in expression.");
        free(node);
        return NULL;
    }
}

ASTNode *parse_array_expression(Parser *parser)
{
    Token start = parser_consume(parser, TOKEN_LEFT_BRACKET, "Expected '[' for array.");

    ASTNode **elements = NULL;
    int count = 0;

    if (!parser_check(parser, TOKEN_RIGHT_BRACKET))
    {
        for (;;)
        {
            ASTNode *element = parse_expression(parser);
            elements = (ASTNode **)realloc(elements, sizeof(ASTNode *) * (count + 1));
            elements[count++] = element;

            if (!parser_match(parser, TOKEN_COMMA))
                break;
            if (parser_check(parser, TOKEN_RIGHT_BRACKET)) // <-- allow trailing comma
                break;
        }
    }

    parser_consume(parser, TOKEN_RIGHT_BRACKET, "Expected ']' after array elements.");

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_ARRAY_EXPR;
    node->original_token = start;
    node->array_expr.elements = elements;
    node->array_expr.length = count;
    return node;
}

ASTNode *parse_object_expression(Parser *parser)
{
    Token start = parser_consume(parser, TOKEN_LEFT_BRACE, "Expected '{' for object.");

    char **keys = NULL;
    ASTNode **values = NULL;
    int count = 0;

    if (!parser_check(parser, TOKEN_RIGHT_BRACE))
    {
        for (;;)
        {
            // allow: { } or { a: 1 } or { a: 1, } or { a:1, b:2 }
            Token key_token = parser_consume(parser, TOKEN_IDENTIFIER, "Expected key in object.");
            parser_consume(parser, TOKEN_COLON, "Expected ':' after key.");
            ASTNode *value = parse_expression(parser);

            keys = (char **)realloc(keys, sizeof(char *) * (count + 1));
            values = (ASTNode **)realloc(values, sizeof(ASTNode *) * (count + 1));
            keys[count] = strndup(key_token.start, key_token.length);
            values[count] = value;
            count++;

            if (!parser_match(parser, TOKEN_COMMA))
                break;
            if (parser_check(parser, TOKEN_RIGHT_BRACE)) // <-- allow trailing comma
                break;
        }
    }

    parser_consume(parser, TOKEN_RIGHT_BRACE, "Expected '}' after object entries.");

    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    node->type = AST_NODE_OBJECT_EXPR;
    node->original_token = start;
    node->object_expr.keys = keys;
    node->object_expr.values = values;
    node->object_expr.length = count;
    return node;
}

/* Legacy helper kept for callers that only have a TokenType. */
OperatorType token_to_operator(TokenType type)
{
    switch (type)
    {
    case TOKEN_PLUS:
        return OPERATOR_ADD;
    case TOKEN_MINUS:
        return OPERATOR_SUB;
    case TOKEN_STAR:
        return OPERATOR_MUL;
    case TOKEN_SLASH:
        return OPERATOR_DIV;
    case TOKEN_PERCENT:
        return OPERATOR_MOD;
    case TOKEN_EQUAL:
        return OPERATOR_EQUAL;
    case TOKEN_NOT_EQUAL:
        return OPERATOR_NOT_EQUAL;
    case TOKEN_LESS:
        return OPERATOR_LESS;
    case TOKEN_LESS_EQUAL:
        return OPERATOR_LESS_EQUAL;
    case TOKEN_GREATER:
        return OPERATOR_GREATER;
    case TOKEN_GREATER_EQUAL:
        return OPERATOR_GREATER_EQUAL;
    case TOKEN_AND:
        return OPERATOR_AND;
    case TOKEN_OR:
        return OPERATOR_OR;
    case TOKEN_ASSIGN:
        return OPERATOR_ASSIGN;
    case TOKEN_EQUAL_PLUS:
        return OPERATOR_PLUS_ASSIGN;
    case TOKEN_EQUAL_MINUS:
        return OPERATOR_MINUS_ASSIGN;
    case TOKEN_EQUAL_STAR:
        return OPERATOR_MUL_ASSIGN;
    case TOKEN_EQUAL_SLASH:
        return OPERATOR_DIV_ASSIGN;
    case TOKEN_NOT:
        return OPERATOR_NOT;
    case TOKEN_BIT_AND:
        return OPERATOR_BIT_AND;
    case TOKEN_BIT_OR:
        return OPERATOR_BIT_OR;
    case TOKEN_BIT_XOR:
        return OPERATOR_BIT_XOR;
    case TOKEN_SHIFT_LEFT:
        return OPERATOR_SHIFT_LEFT;
    case TOKEN_SHIFT_RIGHT:
        return OPERATOR_SHIFT_RIGHT;
    case TOKEN_NULLISH_COALESCE:
        return OPERATOR_NULLISH_COALESCE;
    default:
        /* No token context here; escalate as internal for now. */
        fprintf(stderr, "Internal parser error: unknown operator token %d\n", (int)type);
        exit(1);
    }
}

bool is_assignment_operator(TokenType type)
{
    return type == TOKEN_ASSIGN || type == TOKEN_EQUAL_PLUS || type == TOKEN_EQUAL_MINUS ||
           type == TOKEN_EQUAL_STAR || type == TOKEN_EQUAL_SLASH;
}
