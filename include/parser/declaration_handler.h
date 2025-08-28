#ifndef DECLARATION_HANDLER_H
#define DECLARATION_HANDLER_H

#include "parser/parser.h"

/* Declaration parsing entry points */
ASTNode *parse_variable_declaration(Parser *parser);
ASTNode *parse_function_declaration(Parser *parser);
ASTNode *parse_class_declaration(Parser *parser);
ASTNode *parse_enum_declaration(Parser *parser);

#endif /* DECLARATION_HANDLER_H */