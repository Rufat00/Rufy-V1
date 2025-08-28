#include "interpreter/statement_executor.h"
#include "interpreter/expression_evaluator.h"
#include "interpreter/declaration_executor.h"
#include "memory/memory.h"
#include "parser/ast.h"
#include "interpreter/interpreter.h"
#include "memory/environment.h"
#include "runtime/prototype.h"
#include "vendor/stb_ds.h"

#include <stdio.h>
#include <stdlib.h>

Value native_generator_next(Interpreter *interp, Value *this_obj, Value *args, int arg_count)
{
    if (this_obj->type != VAL_OBJECT || this_obj->object->type != OBJ_GENERATOR)
    {
        runtime_error_node(ERR_TYPE_RUNTIME, NULL, "Called .next() on non-generator");
        exit(1);
    }

    Object *gen = this_obj->object;
    if (gen->generator.done)
    {
        return make_null_value();
    }

    Environment *prev_env = interp->current_env;
    Object *prev_gen = interp->current_generator;

    interp->current_env = gen->generator.closure;
    interp->current_generator = gen;

    while (arrlen(gen->generator.frames) > 0)
    {
        GeneratorFrame *frame = &gen->generator.frames[arrlen(gen->generator.frames) - 1];

        // Finished all statements in this block → pop it
        if (frame->block->type == AST_NODE_BLOCK_STATEMENT &&
            frame->index >= frame->block->block.statement_count)
        {
            arrpop(gen->generator.frames);
            continue;
        }

        ASTNode *stmt = NULL;
        if (frame->block->type == AST_NODE_BLOCK_STATEMENT)
        {
            stmt = frame->block->block.statements[frame->index++];
        }
        else
        {
            // If somehow we got a non-block frame, just pop it
            arrpop(gen->generator.frames);
            continue;
        }

        switch (stmt->type)
        {
        case AST_NODE_BLOCK_STATEMENT:
        {
            GeneratorFrame new_frame = {stmt, 0};
            arrput(gen->generator.frames, new_frame);
            break;
        }

        case AST_NODE_WHILE_STATEMENT:
        {
            if (!is_truthy(evaluate_expression(interp, stmt->while_statement.condition)))
            {
                // Condition failed, move past loop
                break;
            }
            // Keep loop frame index where it is so we re-check condition next time
            frame->index--;
            GeneratorFrame body_frame = {stmt->while_statement.body, 0};
            arrput(gen->generator.frames, body_frame);
            break;
        }

        case AST_NODE_IF_STATEMENT:
        {
            if (is_truthy(evaluate_expression(interp, stmt->if_statement.condition)))
            {
                GeneratorFrame then_frame = {stmt->if_statement.then_branch, 0};
                arrput(gen->generator.frames, then_frame);
            }
            else if (stmt->if_statement.else_branch)
            {
                GeneratorFrame else_frame = {stmt->if_statement.else_branch, 0};
                arrput(gen->generator.frames, else_frame);
            }
            break;
        }

        case AST_NODE_YIELD_STATEMENT:
        {
            Value yield_val = make_null_value();
            if (stmt->return_statement.expression != NULL)
            {
                yield_val = evaluate_expression(interp, stmt->return_statement.expression);
            }
            gen->generator.current = yield_val;

            interp->current_env = prev_env;
            interp->current_generator = prev_gen;
            return gen->generator.current;
        }

        default:
        {
            execute_statement(interp, stmt);
            if (interp->is_returning)
            {
                interp->is_returning = false;
                gen->generator.done = true;
                interp->current_env = prev_env;
                interp->current_generator = prev_gen;
                return make_null_value();
            }
            break;
        }
        }
    }

    // If we fall out, generator is done
    gen->generator.done = true;
    interp->current_env = prev_env;
    interp->current_generator = prev_gen;
    return make_null_value();
}

void init_generator_prototype(Interpreter *interp)
{
    Object *proto = alloc_object();

    // Attach .next method
    Value next_fn = make_native_value("next", native_generator_next);
    object_set_property(make_object_value(proto), make_string_value("next"), next_fn);

    interp->generator_proto = proto;
}