#include "runtime/stdlib_core.h"
#include "memory/value.h"
#include "memory/object.h"
#include "interpreter/interpreter.h"
#include "lexer/lexer.h"
#include "lexer/token.h"
#include "parser/parser.h"
#include "parser/statement_handler.h"
#include "interpreter/statement_executor.h"
#include "interpreter/expression_evaluator.h"
#include "utils/error_handler.h"

Value native_typeof(Interpreter *interp __attribute__((unused)), Value *self_value __attribute__((unused)), Value *args, int arg_count)
{
    if (arg_count < 1)
        return make_string_value("undefined");

    Value v = args[0];
    switch (v.type)
    {
    case VAL_NUMBER:
        return make_string_value("number");
    case VAL_BOOL:
        return make_string_value("boolean");
    case VAL_NULL:
        return make_string_value("null");
    case VAL_OBJECT:
        switch (v.object->type)
        {
        case OBJ_STRING:
            return make_string_value("string");
        case OBJ_ARRAY:
            return make_string_value("array");
        case OBJ_FUNCTION:
            return make_string_value("function");
        case OBJ_NATIVE:
            return make_string_value("function");
        default:
            return make_string_value("object");
        }
    default:
        return make_string_value("undefined");
    }
}

Value eval_code(Interpreter *interp, const char *source)
{
    int token_count = 0;
    Token *tokens = lexer_tokenize(source, "<eval>", &token_count);

    Parser parser = {
        .tokens = tokens,
        .yield_encountered = false};

    // parse a single statement or expression
    ASTNode *node = NULL;
    Value result = make_null_value();

    if (parser_is_at_end(&parser))
        return result;

    // Decide: expression or statement
    node = parse_statement(&parser);

    if (!node)
        return result;

    if (node->type == AST_NODE_EXPRESSION_STATEMENT)
    {
        result = evaluate_expression(interp, node->expression_statement.expression);
    }
    if (node->type == AST_NODE_FUNCTION_DECLARATION)
    {
        // Allocate function object manually
        Object *fn = alloc_function(
            node->function_declaration.name,
            node->function_declaration.parameters,
            node->function_declaration.defaults,
            node->function_declaration.param_count,
            node->function_declaration.body,
            interp->current_env, // closure
            node->function_declaration.is_generator);
        return make_object_value(fn);
    }

    else
    {
        result = execute_statement(interp, node);
    }

    return result;
}

void register_core(Interpreter *interp)
{
    env_define(interp->globals, "typeof", make_native_value("typeof", native_typeof));
}
