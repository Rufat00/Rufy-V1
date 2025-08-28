#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "memory/value.h"
#include "memory/object.h"
#include "memory/memory.h"

Value make_null_value(void)
{
    return (Value){.type = VAL_NULL};
}

Value make_none_value(void)
{
    return (Value){.type = VAL_NONE};
}

Value make_bool_value(bool value)
{
    return (Value){.type = VAL_BOOL, .boolean = value};
}

Value make_number_value(double value)
{
    return (Value){.type = VAL_NUMBER, .number = value};
}

Value make_string_value(const char *text)
{
    Object *obj = alloc_string(text);
    return make_object_value(obj);
}

Value make_object_value(Object *obj)
{
    return (Value){.type = VAL_OBJECT, .object = obj};
}

Value make_native_value(const char *name, NativeFn fn)
{
    Object *native_obj = alloc_native(name, fn);
    return make_object_value(native_obj);
}

bool is_string_value(Value value)
{
    return is_object_type(value, OBJ_STRING);
}

bool is_number_value(Value value)
{
    return value.type == VAL_NUMBER;
}

bool is_null_value(Value value)
{
    return value.type == VAL_NULL;
}

bool is_bool_value(Value value)
{
    return value.type == VAL_BOOL;
}

bool is_array_value(Value value)
{
    return is_object_type(value, OBJ_ARRAY);
}

bool is_function_value(Value value)
{
    return is_object_type(value, OBJ_FUNCTION) || is_object_type(value, OBJ_NATIVE);
}

bool is_object_value(Value value)
{
    return is_object_type(value, OBJ_OBJECT);
}
