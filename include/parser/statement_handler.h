#ifndef STATEMENT_HANDLER_H
#define STATEMENT_HANDLER_H

#include "parser/parser.h"

/* Statement parsing entry points */
ASTNode *parse_statement(Parser *parser);
ASTNode *parse_block(Parser *parser);
ASTNode *parse_if_statement(Parser *parser);
ASTNode *parse_while_statement(Parser *parser);
ASTNode *parse_for_statement(Parser *parser);
ASTNode *parse_return_statement(Parser *parser);
ASTNode *parse_yield_statement(Parser *parser);
ASTNode *parse_expression_statement(Parser *parser);
ASTNode *parse_import_statement(Parser *parser);
ASTNode *parse_break_statement(Parser *parser);
ASTNode *parse_continue_statement(Parser *parser);
ASTNode *parse_switch_statement(Parser *parser);
ASTNode *parse_case_clause(Parser *parser);
ASTNode *parse_export_statement(Parser *parser);

#endif /* STATEMENT_HANDLER_H */