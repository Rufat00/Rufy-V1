#include "interpreter/statement_executor.h"
#include "interpreter/expression_evaluator.h"
#include "interpreter/declaration_executor.h"
#include "memory/memory.h"
#include "parser/ast.h"
#include "interpreter/interpreter.h"
#include "linker.h"
#include "utils/error_handler.h"
#include "vendor/stb_ds.h"

#include <stdio.h>
#include <stdlib.h>

Value execute_statement(Interpreter *interpreter, ASTNode *stmt)
{
    switch (stmt->type)
    {
    case AST_NODE_BLOCK_STATEMENT:
        return execute_block(interpreter, stmt, new_environment(interpreter->current_env));
    case AST_NODE_IF_STATEMENT:
        return execute_if(interpreter, stmt);
    case AST_NODE_WHILE_STATEMENT:
        return execute_while(interpreter, stmt);
    case AST_NODE_FOR_STATEMENT:
        return execute_for(interpreter, stmt);
    case AST_NODE_RETURN_STATEMENT:
        return execute_return(interpreter, stmt);
    case AST_NODE_YIELD_STATEMENT:
        return execute_yield(interpreter, stmt);
    case AST_NODE_EXPRESSION_STATEMENT:
        return execute_expression_statement(interpreter, stmt);
    case AST_NODE_VARIABLE_DECLARATION:
        return execute_variable_declaration(interpreter, stmt);
    case AST_NODE_FUNCTION_DECLARATION:
        return execute_function_declaration(interpreter, stmt);
    case AST_NODE_CLASS_DECLARATION:
        return execute_class_declaration(interpreter, stmt);
    case AST_NODE_ENUM_DECLARATION:
        return execute_enum_declaration(interpreter, stmt);
    case AST_NODE_IMPORT_DECLARATION:
        return execute_import_declaration(interpreter, stmt);
    case AST_NODE_EXPORT_DECLARATION:
        return make_none_value();
    case AST_NODE_SWITCH_STATEMENT:
        return execute_switch(interpreter, stmt);
    case AST_NODE_CASE_CLAUSE:
        return execute_statement(interpreter, stmt->case_clause.body);
    case AST_NODE_BREAK_STATEMENT:
        return execute_break(interpreter, stmt);
    case AST_NODE_CONTINUE_STATEMENT:
        return execute_continue(interpreter, stmt);
    default:
        runtime_error_node(ERR_TYPE_INTERNAL, stmt, "Unknown statement type: %d", stmt->type);
        exit(1);
    }
}

Value execute_block(Interpreter *interpreter, ASTNode *block, Environment *env)
{
    Environment *previous = interpreter->current_env;
    interpreter->current_env = env;

    if (interpreter->current_generator)
    {
        Object *gen = interpreter->current_generator;
        GeneratorFrame frame = {block, 0};
        arrput(gen->generator.frames, frame);
        interpreter->current_env = previous;
        return make_none_value();
    }

    for (int i = 0; i < block->block.statement_count; i++)
    {
        ASTNode *stmt = block->block.statements[i];
        execute_statement(interpreter, stmt);

        if (interpreter->is_returning || interpreter->is_breaking || interpreter->is_continuing)
            break;
    }

    interpreter->current_env = previous;
    env_release(env);

    return make_none_value();
}

Value execute_if(Interpreter *interpreter, ASTNode *stmt)
{
    Value condition = evaluate_expression(interpreter, stmt->if_statement.condition);

    if (is_truthy(condition))
        return execute_statement(interpreter, stmt->if_statement.then_branch);
    else if (stmt->if_statement.else_branch != NULL)
        return execute_statement(interpreter, stmt->if_statement.else_branch);

    return make_none_value();
}

Value execute_while(Interpreter *interp, ASTNode *stmt)
{
    if (interp->current_generator)
    {
        Object *gen = interp->current_generator;
        // Save the while statement itself so .next() can re-evaluate it
        GeneratorFrame loop_frame = {stmt, 0};
        arrput(gen->generator.frames, loop_frame);
        return make_none_value();
    }

    // Normal non-generator execution
    while (is_truthy(evaluate_expression(interp, stmt->while_statement.condition)))
    {
        execute_statement(interp, stmt->while_statement.body);
        if (interp->is_breaking)
        {
            interp->is_breaking = false;
            break;
        }
        if (interp->is_returning)
            return interp->return_value;
        if (interp->is_continuing)
        {
            interp->is_continuing = false;
            continue;
        }
    }
    return make_none_value();
}

Value execute_for(Interpreter *interpreter, ASTNode *stmt)
{
    Value iterable = evaluate_expression(interpreter, stmt->for_statement.iterable);
    Value generator = iterable;

    // If not a generator, call its .iterator() to get one
    if (!(iterable.type == VAL_OBJECT && iterable.object->type == OBJ_GENERATOR))
    {
        Value iter_fn = object_get_property_with_prototype(interpreter, iterable, make_string_value("iterator"));
        generator = call_function(interpreter, iter_fn, iterable, NULL, 0);
        generator = call_function(interpreter, generator, iterable, NULL, 0);
    }

    // Loop
    while (true)
    {
        Value next_val = call_function(
            interpreter,
            object_get_property_with_prototype(interpreter, generator, make_string_value("next")),
            generator,
            NULL, 0);
        if (next_val.type == VAL_NULL)
            break;

        env_define(interpreter->current_env, stmt->for_statement.iterator_name, next_val);
        execute_statement(interpreter, stmt->for_statement.body);

        if (interpreter->is_breaking)
        {
            interpreter->is_breaking = false;
            break;
        }
        if (interpreter->is_returning)
            return;
        if (interpreter->is_continuing)
        {
            interpreter->is_continuing = false;
            continue;
        }
    }
}

Value execute_return(Interpreter *interpreter, ASTNode *stmt)
{
    Value return_value = make_null_value();

    if (stmt->return_statement.expression != NULL)
        return_value = evaluate_expression(interpreter, stmt->return_statement.expression);

    if (return_value.type == VAL_OBJECT)
        retain(return_value.object);

    interpreter->is_returning = true;
    interpreter->return_value = return_value;

    return return_value;
}

Value execute_yield(Interpreter *interpreter, ASTNode *stmt)
{
    if (!interpreter->current_generator)
    {
        runtime_error_node(ERR_TYPE_RUNTIME, stmt, "'yield' outside generator");
        exit(1);
    }

    Object *gen = interpreter->current_generator;
    Value yield_val = make_null_value();

    if (stmt->return_statement.expression != NULL)
    {
        yield_val = evaluate_expression(interpreter, stmt->return_statement.expression);
    }

    gen->generator.current = yield_val;

    // Don't change frame->index here — let .next() resume after this yield
    return yield_val;
}

Value execute_expression_statement(Interpreter *interpreter, ASTNode *stmt)
{
    evaluate_expression(interpreter, stmt->expression_statement.expression);
    return make_none_value();
}

Value execute_switch(Interpreter *interpreter, ASTNode *stmt)
{
    Value switch_value = evaluate_expression(interpreter, stmt->switch_statement.expression);
    Value result = make_none_value();
    bool matched = false;

    for (int i = 0; i < stmt->switch_statement.case_count; i++)
    {
        ASTNode *case_clause = stmt->switch_statement.cases[i];
        Value case_value = evaluate_expression(interpreter, case_clause->case_clause.match_expression);

        if (values_equal(switch_value, case_value))
        {
            matched = true;
            result = execute_statement(interpreter, case_clause->case_clause.body);
            if (interpreter->is_breaking || interpreter->is_returning || interpreter->is_continuing)
                goto cleanup;
        }
        else if (matched)
        {
            result = execute_statement(interpreter, case_clause->case_clause.body);
            if (interpreter->is_breaking || interpreter->is_returning || interpreter->is_continuing)
                goto cleanup;
        }
    }

    if (!matched && stmt->switch_statement.default_case != NULL)
        result = execute_statement(interpreter, stmt->switch_statement.default_case);

cleanup:
    if (interpreter->is_breaking)
        interpreter->is_breaking = false;

    return result;
}

Value execute_break(Interpreter *interpreter, ASTNode *stmt __attribute__((unused)))
{
    interpreter->is_breaking = true;
    return make_none_value();
}

Value execute_continue(Interpreter *interpreter, ASTNode *stmt __attribute__((unused)))
{
    interpreter->is_continuing = true;
    return make_none_value();
}

Value execute_import_declaration(Interpreter *interpreter, ASTNode *stmt)
{
    typeof(stmt->import_declaration) *decl = &stmt->import_declaration;
    char *resolved_path = resolve_import_path(interpreter->current_file, decl->module_path);
    Value exports = execute_module(interpreter, resolved_path);

    /* Side-effect only import */
    if (decl->is_side_effect_only)
    {
        free(resolved_path);
        return make_none_value();
    }

    /* Default import */
    if (decl->default_name)
    {
        Value def = object_get_property(exports, make_string_value(decl->default_name));
        if (def.type == VAL_NULL)
        {
            runtime_error_node(ERR_TYPE_NAME, stmt, "Default export not found in '%s'", resolved_path);
            free(resolved_path);
            exit(1);
        }
        env_define(interpreter->current_env, decl->default_name, def);
    }

    /* Named imports: import { a, b as x } from ... */
    for (int i = 0; i < decl->name_count; i++)
    {
        const char *name = decl->names[i];
        const char *alias = decl->aliases[i] ? decl->aliases[i] : name;

        Value def = object_get_property(exports, make_string_value(name));
        if (def.type == VAL_NULL)
        {
            runtime_error_node(ERR_TYPE_NAME, stmt, "Export '%s' not found in '%s'", name, resolved_path);
            free(resolved_path);
            exit(1);
        }
        env_define(interpreter->current_env, alias, def);
    }

    free(resolved_path);
    return make_none_value();
}
