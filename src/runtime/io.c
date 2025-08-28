#include <stdio.h>
#include <stdbool.h>
#include "memory/value.h"
#include "memory/object.h"
#include "interpreter/interpreter.h"

#include "vendor/stb_ds.h"

#define MAX_PRINT_DEPTH 6

/* Simple stack of seen objects to detect cycles */
static bool seen_contains(Object **stack, int n, Object *o)
{
    for (int i = 0; i < n; i++)
        if (stack[i] == o)
            return true;
    return false;
}
static void seen_push(Object **stack, int *n, Object *o) { stack[(*n)++] = o; }
static void seen_pop(int *n)
{
    if (*n > 0)
        (*n)--;
}

static void print_escaped_string(const char *s)
{
    fputc('"', stdout);
    for (; *s; s++)
    {
        unsigned char c = (unsigned char)*s;
        switch (c)
        {
        case '\\':
            fputs("\\\\", stdout);
            break;
        case '"':
            fputs("\\\"", stdout);
            break;
        case '\n':
            fputs("\\n", stdout);
            break;
        case '\r':
            fputs("\\r", stdout);
            break;
        case '\t':
            fputs("\\t", stdout);
            break;
        default:
            if (c < 32)
                fprintf(stdout, "\\x%02X", c);
            else
                fputc(c, stdout);
        }
    }
    fputc('"', stdout);
}

static void print_value_inner(Value v, int depth, bool in_container, Object **seen, int *seen_n);

static void print_array(Object *arr, int depth, Object **seen, int *seen_n)
{
    if (depth > MAX_PRINT_DEPTH)
    {
        fputs("[...]", stdout);
        return;
    }
    if (seen_contains(seen, *seen_n, arr))
    {
        fputs("[<cycle>]", stdout);
        return;
    }

    seen_push(seen, seen_n, arr);
    fputc('[', stdout);
    for (int i = 0; i < arr->array.length; i++)
    {
        if (i)
            fputs(", ", stdout);
        print_value_inner(arr->array.elements[i], depth + 1, true, seen, seen_n);
    }
    fputc(']', stdout);
    seen_pop(seen_n);
}

static void print_object(Object *obj, int depth, Object **seen, int *seen_n)
{
    if (depth > MAX_PRINT_DEPTH)
    {
        fputs("{...}", stdout);
        return;
    }
    if (seen_contains(seen, *seen_n, obj))
    {
        fputs("{<cycle>}", stdout);
        return;
    }

    seen_push(seen, seen_n, obj);
    fputc('{', stdout);
    int first = 1;
    for (int i = 0; i < shlen(obj->object.table); i++)
    {
        if (!first)
            fputs(", ", stdout);
        first = 0;
        const char *k = obj->object.table[i].key;
        print_escaped_string(k);
        fputs(": ", stdout);
        print_value_inner(obj->object.table[i].value, depth + 1, true, seen, seen_n);
    }
    fputc('}', stdout);
    seen_pop(seen_n);
}

static void print_value_inner(Value v, int depth, bool in_container, Object **seen, int *seen_n)
{
    switch (v.type)
    {
    case VAL_NULL:
        fputs("null", stdout);
        break;
    case VAL_BOOL:
        fputs(v.boolean ? "true" : "false", stdout);
        break;
    case VAL_NUMBER:
        fprintf(stdout, "%g", v.number);
        break;
    case VAL_OBJECT:
    {
        Object *o = v.object;
        if (!o)
        {
            fputs("[object:null]", stdout);
            break;
        }
        switch (o->type)
        {
        case OBJ_STRING:
            if (in_container)
                print_escaped_string(o->string.chars);
            else
                fputs(o->string.chars, stdout); /* keep existing top-level behavior */
            break;
        case OBJ_ARRAY:
            print_array(o, depth, seen, seen_n);
            break;
        case OBJ_OBJECT:
            print_object(o, depth, seen, seen_n);
            break;
        case OBJ_FUNCTION:
            if (o->function.name)
                fprintf(stdout, "[Function %s]", o->function.name);
            else
                fputs("[Function]", stdout);
            break;
        case OBJ_NATIVE:
            if (o->native.name)
                fprintf(stdout, "[NativeFunction %s]", o->native.name);
            else
                fputs("[NativeFunction]", stdout);
            break;
        default:
            fputs("[object]", stdout);
            break;
        }
        break;
    }
    default:
        fputs("[unknown]", stdout);
    }
}

Value native_print(Interpreter *interp __attribute__((unused)),
                   Value *self_value __attribute__((unused)),
                   Value *args, int arg_count)
{
    /* small fixed stack for cycle detection */
    Object *seen[256];
    int seen_n = 0;

    for (int i = 0; i < arg_count; i++)
    {
        if (i)
            fputc(' ', stdout);
        print_value_inner(args[i], /*depth*/ 0, /*in_container*/ false, seen, &seen_n);
    }
    fputc('\n', stdout);
    return make_null_value();
}

void register_std_io(Interpreter *interp)
{
    Object *io = alloc_object();

    // Register the 'print' function
    Value print_fn = make_native_value("print", native_print);
    object_set_property(make_object_value(io), make_string_value("print"), print_fn);

    // Add to loaded modules
    Value exports = make_object_value(io);
    shput(interp->loaded_modules, strdup("std/io"), exports);
}
