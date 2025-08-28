#ifndef EXPRESSION_EVALUATOR_H
#define EXPRESSION_EVALUATOR_H

#include "parser/ast.h"
#include "interpreter.h"
#include "memory/value.h"

/* Evaluates any expression node and returns a runtime Value */
Value evaluate_expression(Interpreter *interpreter, ASTNode *expr);

/* Unary operation handler: -x, !x, ~x */
Value eval_unary(OperatorType op, Value right);

/* Binary operation handler: x + y, x < y, etc. */
Value eval_binary(OperatorType op, Value left, Value right);

/* Function call handler: fn(...args) */
Value call_function(Interpreter *interpreter, Value callee, Value self_value, Value *args, int arg_count);

bool values_equal(Value a, Value b);
/* Truthiness checker: used in if, while, logical ops */
bool is_truthy(Value value);

#endif /* EXPRESSION_EVALUATOR_H */
