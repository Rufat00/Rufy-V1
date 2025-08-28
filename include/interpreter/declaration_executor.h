#ifndef DECLARATION_EXECUTOR_H
#define DECLARATION_EXECUTOR_H

#include "interpreter/interpreter.h"
#include "parser/ast.h"
#include "memory/environment.h"
#include "memory/value.h"

Value execute_variable_declaration(Interpreter *interpreter, ASTNode *stmt);
Value execute_function_declaration(Interpreter *interpreter, ASTNode *stmt);
Value execute_enum_declaration(Interpreter *interpreter, ASTNode *stmt);
Value execute_class_declaration(Interpreter *interpreter, ASTNode *stmt);

#endif // DECLARATION_EXECUTOR_H