#ifndef EXPRESSION_HANDLER_H
#define EXPRESSION_HANDLER_H

#include "parser/parser.h"
#include "parser/ast.h"

/* Expression parsing entry points */
ASTNode *parse_expression(Parser *parser);
ASTNode *parse_assignment(Parser *parser);
ASTNode *parse_logical_or(Parser *parser);
ASTNode *parse_logical_and(Parser *parser);
ASTNode *parse_equality(Parser *parser);
ASTNode *parse_comparison(Parser *parser);
ASTNode *parse_term(Parser *parser);
ASTNode *parse_factor(Parser *parser);
ASTNode *parse_unary(Parser *parser);
ASTNode *parse_call(Parser *parser);
ASTNode *parse_primary(Parser *parser);
ASTNode *parse_array_expression(Parser *parser);
ASTNode *parse_object_expression(Parser *parser);

/* (declared for future use) */
ASTNode *parse_bitwise_or(Parser *parser);
ASTNode *parse_bitwise_xor(Parser *parser);
ASTNode *parse_bitwise_and(Parser *parser);
ASTNode *parse_bitshift(Parser *parser);

OperatorType token_to_operator(TokenType type);
bool is_assignment_operator(TokenType type);
bool is_binary_operator(TokenType type);

#endif /* EXPRESSION_HANDLER_H */