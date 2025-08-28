#include "interpreter/statement_executor.h"
#include "interpreter/expression_evaluator.h"
#include "interpreter/declaration_executor.h"
#include "memory/memory.h"
#include "parser/ast.h"
#include "interpreter/interpreter.h"
#include "memory/environment.h"
#include "runtime/prototype.h"
#include "vendor/stb_ds.h"
#include "runtime/stdlib_core.h"

#include <stdio.h>
#include <stdlib.h>

Value array_iterator(Interpreter *interp, Value *this_obj, Value *args, int arg_count)
{
    if (this_obj->type != VAL_OBJECT || this_obj->object->type != OBJ_ARRAY)
    {
        runtime_error_node(ERR_TYPE_RUNTIME, NULL, "Array.iterator called on non-array");
        exit(1);
    }

    const char *builtin_array_iterator_src =
        "fn iterator() { let i = 0; while (i < self.length()) { yield self[i]; i = i + 1; } }";

    // parse + eval it at startup
    return eval_code(interp, builtin_array_iterator_src);
}

Value native_array_length(Interpreter *interp, Value *this_obj, Value *args, int arg_count)
{
    if (!this_obj || this_obj->type != VAL_OBJECT || this_obj->object->type != OBJ_ARRAY)
        return make_null_value();

    return make_number_value(this_obj->object->array.length);
}

void init_array_prototype(Interpreter *interp)
{
    Object *proto = alloc_object();

    object_set_property(
        make_object_value(proto),
        make_string_value("length"),
        make_native_value("length", native_array_length));
    object_set_property(make_object_value(proto), make_string_value("iterator"),
                        make_native_value("iterator", array_iterator));

    interp->array_proto = proto;
}