#ifndef STATEMENT_EXECUTOR_H
#define STATEMENT_EXECUTOR_H

#include "interpreter/interpreter.h"
#include "parser/ast.h"
#include "memory/environment.h"
#include "memory/value.h"

Value execute_statement(Interpreter *interpreter, ASTNode *stmt);
Value execute_block(Interpreter *interpreter, ASTNode *block, Environment *env);
Value execute_if(Interpreter *interpreter, ASTNode *stmt);
Value execute_while(Interpreter *interpreter, ASTNode *stmt);
Value execute_for(Interpreter *interpreter, ASTNode *stmt);
Value execute_return(Interpreter *interpreter, ASTNode *stmt);
Value execute_yield(Interpreter *interpreter, ASTNode *stmt);
Value execute_expression_statement(Interpreter *interpreter, ASTNode *stmt);
Value execute_import_declaration(Interpreter *interpreter, ASTNode *stmt);
Value execute_switch(Interpreter *interpreter, ASTNode *stmt);
Value execute_break(Interpreter *interpreter, ASTNode *stmt);
Value execute_continue(Interpreter *interpreter, ASTNode *stmt);

#endif // STATEMENT_EXECUTOR_H
