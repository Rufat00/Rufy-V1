#include "interpreter/expression_evaluator.h"
#include "interpreter/interpreter.h"
#include "interpreter/statement_executor.h"
#include "memory/environment.h"
#include "memory/memory.h"
#include "memory/value.h"
#include "memory/object.h"
#include "parser/ast.h"
#include "utils/utils.h"
#include "utils/error_handler.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>

static Value eval(Interpreter *interpreter, ASTNode *expr);

Value evaluate_expression(Interpreter *interpreter, ASTNode *expr)
{
    return eval(interpreter, expr);
}

static Value eval(Interpreter *interpreter, ASTNode *expr)
{
    switch (expr->type)
    {
    case AST_NODE_LITERAL:
        switch (expr->literal.kind)
        {
        case LITERAL_NUMBER:
            return make_number_value(expr->literal.number_value);
        case LITERAL_STRING:
            return make_string_value(strdup(expr->literal.string_value));
        case LITERAL_BOOL:
            return make_bool_value(expr->literal.bool_value);
        case LITERAL_NULL:
            return make_null_value();
        default:
            return make_none_value();
        }

    case AST_NODE_IDENTIFIER:
    {
        Value val;

        if (env_get(interpreter->current_env, expr->identifier.name, &val))
            return val;

        if (interpreter->globals != interpreter->current_env &&
            env_get(interpreter->globals, expr->identifier.name, &val))
            return val;

        runtime_error_node(ERR_TYPE_NAME, expr, "Undefined variable '%s'", expr->identifier.name);
        exit(1);
    }

    case AST_NODE_UNARY_EXPR:
    {
        Value right = eval(interpreter, expr->unary_expr.operand);
        return eval_unary(expr->unary_expr.operator_type, right);
    }

    case AST_NODE_BINARY_EXPR:
    {
        Value left = eval(interpreter, expr->binary_expr.left);
        Value right = eval(interpreter, expr->binary_expr.right);
        return eval_binary(expr->binary_expr.operator_type, left, right);
    }

    case AST_NODE_ASSIGNMENT_EXPR:
    {
        Value value = eval(interpreter, expr->assignment_expr.value);
        ASTNode *target = expr->assignment_expr.target;
        OperatorType op = expr->assignment_expr.operator_type;

        /* Identifier assignment */
        if (target->type == AST_NODE_IDENTIFIER)
        {
            const char *name = target->identifier.name;

            if (op != OPERATOR_ASSIGN)
            {
                Value original;
                if (!env_get(interpreter->current_env, name, &original))
                {
                    runtime_error_node(ERR_TYPE_NAME, target, "Undefined variable '%s'", name);
                    exit(1);
                }
                value = eval_binary(op, original, value);
            }

            if (env_check_is_constant(interpreter->current_env, name))
            {
                runtime_error_node(ERR_TYPE_MEMORY, target, "Assignment to constant variable: '%s'", name);
                exit(1);
            }

            if (!env_set(interpreter->current_env, name, value))
                env_define(interpreter->current_env, name, value);

            return value;
        }
        /* Member assignment (obj.prop += 1) */
        else if (target->type == AST_NODE_MEMBER_EXPR)
        {
            Value object = eval(interpreter, target->member_expr.object);
            Value key = target->member_expr.computed
                            ? eval(interpreter, target->member_expr.property)
                            : make_string_value(strdup(target->member_expr.property->literal.string_value));

            if (op != OPERATOR_ASSIGN)
            {
                Value original = object_get_property_with_prototype(interpreter, object, key);
                value = eval_binary(op, original, value);
            }

            object_set_property(object, key, value);
            return value;
        }

        runtime_error_node(ERR_TYPE_SYNTAX, expr, "Invalid assignment target");
        exit(1);
    }

    case AST_NODE_LOGICAL_EXPR:
    {
        Value left = eval(interpreter, expr->logical_expr.left);
        if (expr->logical_expr.operator_type == OPERATOR_OR)
        {
            if (is_truthy(left))
                return left;
        }
        else
        {
            if (!is_truthy(left))
                return left;
        }
        return eval(interpreter, expr->logical_expr.right);
    }

    case AST_NODE_FUNCTION_EXPR:
    {
        Object *func = alloc_function(
            expr->function_declaration.name,
            expr->function_declaration.parameters,
            expr->function_declaration.defaults,
            expr->function_declaration.param_count,
            expr->function_declaration.body,
            interpreter->current_env,
            expr->function_declaration.is_generator);
        return make_object_value(func);
    }

    case AST_NODE_CALL_EXPR:
    {
        Value callee_val;
        Value self_value = make_null_value();

        if (expr->call_expr.callee->type == AST_NODE_MEMBER_EXPR)
        {
            Value obj = eval(interpreter, expr->call_expr.callee->member_expr.object);
            callee_val = object_get_property_with_prototype(
                interpreter, obj,
                expr->call_expr.callee->member_expr.computed
                    ? eval(interpreter, expr->call_expr.callee->member_expr.property)
                    : make_string_value(strdup(expr->call_expr.callee->member_expr.property->literal.string_value)));
            self_value = obj; // THIS is the object we should pass as this_obj
        }
        else
        {
            callee_val = eval(interpreter, expr->call_expr.callee);
            self_value = make_null_value();
        }

        Value *args = (Value *)malloc(sizeof(Value) * expr->call_expr.argument_count);
        for (int i = 0; i < expr->call_expr.argument_count; i++)
            args[i] = eval(interpreter, expr->call_expr.arguments[i]);

        return call_function(interpreter, callee_val, self_value, args, expr->call_expr.argument_count);
    }

    case AST_NODE_MEMBER_EXPR:
    {
        Value object = eval(interpreter, expr->member_expr.object);
        Value key = expr->member_expr.computed
                        ? eval(interpreter, expr->member_expr.property)
                        : make_string_value(strdup(expr->member_expr.property->literal.string_value));
        return object_get_property_with_prototype(interpreter, object, key);
    }

    case AST_NODE_ARRAY_EXPR:
    {
        Object *arr = alloc_array(expr->array_expr.length);
        for (int i = 0; i < expr->array_expr.length; i++)
            arr->array.elements[i] = eval(interpreter, expr->array_expr.elements[i]);
        return make_object_value(arr);
    }

    case AST_NODE_OBJECT_EXPR:
    {
        Object *obj = alloc_object();
        for (int i = 0; i < expr->object_expr.length; i++)
        {
            Value key = make_string_value(expr->object_expr.keys[i]);
            Value val = eval(interpreter, expr->object_expr.values[i]);
            object_set_property(make_object_value(obj), key, val);
        }
        return make_object_value(obj);
    }

    default:
        runtime_error_node(ERR_TYPE_INTERNAL, expr, "Unknown expression type: %d", expr->type);
        exit(1);
    }
}

Value eval_unary(OperatorType op, Value right)
{
    switch (op)
    {
    case OPERATOR_NEGATE:
        if (right.type == VAL_NUMBER)
            return make_number_value(-right.number);
        break;

    case OPERATOR_NOT:
        return make_bool_value(!is_truthy(right));

    case OPERATOR_BIT_AND:
        if (right.type == VAL_NUMBER)
            return make_number_value(~((int)right.number));
        break;

    default:
        break;
    }

    /* No AST here; keep message short. */
    fprintf(stderr, "Invalid unary operand for operator %d.\n", op);
    exit(1);
}

Value eval_binary(OperatorType op, Value left, Value right)
{
    switch (op)
    {
    case OPERATOR_EQUAL:
        return make_bool_value(values_equal(left, right));
    case OPERATOR_NOT_EQUAL:
        return make_bool_value(!values_equal(left, right));
    default:
        break;
    }

    if (is_number_value(left) && is_number_value(right))
    {
        int l = (int)left.number;
        int r = (int)right.number;

        switch (op)
        {
        case OPERATOR_ADD:
            return make_number_value(left.number + right.number);
        case OPERATOR_SUB:
            return make_number_value(left.number - right.number);
        case OPERATOR_MUL:
            return make_number_value(left.number * right.number);
        case OPERATOR_DIV:
            if (right.number != 0)
                return make_number_value(left.number / right.number);
            break;
        case OPERATOR_PLUS_ASSIGN:
            return make_number_value(left.number + right.number);
        case OPERATOR_MINUS_ASSIGN:
            return make_number_value(left.number - right.number);
        case OPERATOR_MUL_ASSIGN:
            return make_number_value(left.number * right.number);
        case OPERATOR_DIV_ASSIGN:
            if (right.number != 0)
                return make_number_value(left.number / right.number);
            break;
        case OPERATOR_MOD:
            return make_number_value(l % r);
        case OPERATOR_POW:
            return make_number_value(pow(left.number, right.number));
        case OPERATOR_GREATER:
            return make_bool_value(left.number > right.number);
        case OPERATOR_GREATER_EQUAL:
            return make_bool_value(left.number >= right.number);
        case OPERATOR_LESS:
            return make_bool_value(left.number < right.number);
        case OPERATOR_LESS_EQUAL:
            return make_bool_value(left.number <= right.number);
        case OPERATOR_BIT_AND:
            return make_number_value(l & r);
        case OPERATOR_BIT_OR:
            return make_number_value(l | r);
        case OPERATOR_BIT_XOR:
            return make_number_value(l ^ r);
        case OPERATOR_SHIFT_LEFT:
            return make_number_value(l << r);
        case OPERATOR_SHIFT_RIGHT:
            return make_number_value(l >> r);
        default:
            break;
        }
    }

    if (is_string_value(left) && is_string_value(right))
    {
        if (op == OPERATOR_ADD)
        {
            char *concatenated = concat(left.object->string.chars, right.object->string.chars);
            Value concatenated_string = make_string_value(concatenated);
            free(concatenated);
            return concatenated_string;
        }
    }

    if (op == OPERATOR_NULLISH_COALESCE)
        return (left.type == VAL_NULL) ? right : left;

    fprintf(stderr, "Invalid binary operands for operator %d.\n", op);
    exit(1);
}

Value call_function(Interpreter *interpreter, Value callee, Value self_value, Value *args, int arg_count)
{
    if (callee.type != VAL_OBJECT)
    {
        runtime_error_node(ERR_TYPE_RUNTIME, NULL, "Attempted to call a non-function value.");
        exit(1);
    }

    Object *fn_obj = callee.object;

    /* --- Native function --- */
    if (fn_obj->type == OBJ_NATIVE)
    {
        return fn_obj->native.function(interpreter, &self_value, args, arg_count);
    }

    /* --- User-defined function --- */
    if (fn_obj->type == OBJ_FUNCTION)
    {
        Environment *function_env = new_environment(fn_obj->function.closure);
        env_define(function_env, "self", self_value);

        /* Bind parameters with defaults */
        for (int i = 0; i < fn_obj->function.param_count; i++)
        {
            Value arg;

            if (i < arg_count)
            {
                arg = args[i];
            }
            else if (fn_obj->function.defaults && fn_obj->function.defaults[i])
            {
                arg = evaluate_expression(interpreter, fn_obj->function.defaults[i]);
            }
            else
            {
                arg = make_null_value();
            }

            env_define(function_env, fn_obj->function.parameters[i], arg);
        }

        /* If generator, return generator object without executing */
        if (fn_obj->function.is_generator)
        {
            Object *gen = alloc_generator(
                fn_obj->function.body,       /* ASTNode *block */
                fn_obj->function.parameters, /* char **params */
                fn_obj->function.defaults,   /* ASTNode **defaults */
                fn_obj->function.param_count,
                function_env /* captured env */
            );
            return make_object_value(gen);
        }

        /* Regular function execution */
        Environment *previous_env = interpreter->current_env;
        interpreter->current_env = function_env;

        interpreter->is_returning = false;
        Value result = execute_block(interpreter, fn_obj->function.body, function_env);

        interpreter->current_env = previous_env;

        if (interpreter->is_returning)
        {
            interpreter->is_returning = false;
            Value return_val = interpreter->return_value;
            return return_val;
        }

        return result;
    }

    runtime_error_node(ERR_TYPE_RUNTIME, NULL, "Value is not callable.");
    exit(1);
}

bool values_equal(Value a, Value b)
{
    if (a.type != b.type)
        return false;

    switch (a.type)
    {
    case VAL_NULL:
    case VAL_NONE:
        return true;
    case VAL_BOOL:
        return a.boolean == b.boolean;
    case VAL_NUMBER:
        return a.number == b.number;
    case VAL_OBJECT:
        if (a.object == NULL || b.object == NULL)
            return false;
        if (a.object->type != b.object->type)
            return false;
        if (a.object->type == OBJ_STRING)
            return strcmp(a.object->string.chars, b.object->string.chars) == 0;
        return a.object == b.object;
    default:
        return false;
    }
}

bool is_truthy(Value v)
{
    switch (v.type)
    {
    case VAL_NULL:
        return false;
    case VAL_BOOL:
        return v.boolean;
    case VAL_NUMBER:
        return v.number != 0;
    case VAL_OBJECT:
        return true;
    default:
        return false;
    }
}
