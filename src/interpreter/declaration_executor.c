#include "interpreter/statement_executor.h"
#include "interpreter/expression_evaluator.h"
#include "interpreter/declaration_executor.h"
#include "memory/memory.h"
#include "parser/ast.h"
#include "interpreter/interpreter.h"
#include "linker.h"
#include "utils/error_handler.h"

#include <stdio.h>
#include <stdlib.h>

Value execute_variable_declaration(Interpreter *interpreter, ASTNode *stmt)
{
    const char *name = stmt->variable_declaration.name;
    Value value = make_null_value();

    if (stmt->variable_declaration.initializer != NULL)
        value = evaluate_expression(interpreter, stmt->variable_declaration.initializer);

    env_define_extended(interpreter->current_env, name, value, stmt->variable_declaration.is_constant);
    return make_none_value();
}

Value execute_function_declaration(Interpreter *interpreter, ASTNode *stmt)
{
    Object *func = alloc_function(
        stmt->function_declaration.name ? stmt->function_declaration.name : "",
        stmt->function_declaration.parameters,
        stmt->function_declaration.defaults,
        stmt->function_declaration.param_count,
        stmt->function_declaration.body,
        interpreter->current_env,
        stmt->function_declaration.is_generator);

    Value func_val = make_object_value(func);
    env_define_extended(interpreter->current_env, stmt->function_declaration.name, func_val, true);
    return make_none_value();
}

Value execute_class_declaration(Interpreter *interpreter, ASTNode *stmt)
{
    return make_none_value();
}

Value execute_enum_declaration(Interpreter *interpreter, ASTNode *stmt)
{
    return make_none_value();
}
