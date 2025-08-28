#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "memory/object.h"
#include "memory/memory.h"
#include "memory/environment.h"
#include "parser/ast.h"
#include "utils/utils.h"
#include "interpreter/interpreter.h"

#include "vendor/stb_ds.h"

Object *alloc_string(const char *text)
{
    Object *obj = (Object *)malloc(sizeof(Object));
    obj->type = OBJ_STRING;
    obj->refcount = 1;
    obj->next = NULL;

    obj->string.length = (int)strlen(text);
    obj->string.chars = strdup(text);
    return obj;
}

Object *alloc_array(int length)
{
    Object *obj = (Object *)malloc(sizeof(Object));
    obj->type = OBJ_ARRAY;
    obj->refcount = 1;
    obj->next = NULL;

    obj->array.length = length;
    obj->array.elements = (Value *)calloc((size_t)length, sizeof(Value));
    return obj;
}

Object *alloc_object(void)
{
    Object *obj = (Object *)malloc(sizeof(Object));
    obj->type = OBJ_OBJECT;
    obj->refcount = 1;
    obj->next = NULL;

    obj->object.table = NULL; /* stb_ds grows on demand */
    return obj;
}

Object *alloc_function(const char *name, char **parameters, ASTNode **defaults, int param_count, ASTNode *body, Environment *closure, bool is_generator)
{
    Object *obj = malloc(sizeof(Object));
    obj->type = OBJ_FUNCTION;
    obj->refcount = 1;
    obj->next = NULL;

    // Function name
    obj->function.name = name ? strdup(name) : NULL;

    // Parameter names
    obj->function.parameters = malloc(sizeof(char *) * (size_t)param_count);
    for (int i = 0; i < param_count; i++)
    {
        obj->function.parameters[i] = strdup(parameters[i]);
    }

    // Default parameter expressions
    if (defaults)
    {
        obj->function.defaults = malloc(sizeof(ASTNode *) * (size_t)param_count);
        for (int i = 0; i < param_count; i++)
        {
            obj->function.defaults[i] = defaults[i]; // shallow copy — AST nodes managed by parser/AST lifecycle
        }
    }
    else
    {
        obj->function.defaults = NULL;
    }

    obj->function.param_count = param_count;
    obj->function.body = body;
    obj->function.closure = closure;
    obj->function.is_generator = is_generator;

    env_retain(closure);
    return obj;
}

Object *alloc_native(const char *name, NativeFn fn)
{
    Object *obj = (Object *)malloc(sizeof(Object));
    obj->type = OBJ_NATIVE;
    obj->refcount = 1;
    obj->next = NULL;

    obj->native.name = strdup(name); /* for debugging */
    obj->native.function = fn;

    return obj;
}

Object *alloc_generator(ASTNode *function_body, char **parameters, ASTNode **defaults, int param_count, Environment *closure)
{
    Object *obj = malloc(sizeof(Object));
    obj->type = OBJ_GENERATOR;
    obj->refcount = 1;
    obj->next = NULL;

    obj->generator.function_body = function_body;
    obj->generator.parameters = parameters;
    obj->generator.defaults = defaults;
    obj->generator.param_count = param_count;
    obj->generator.closure = closure;
    obj->generator.done = false;
    obj->generator.current = make_null_value();

    obj->generator.frames = NULL; // For the deep-resume frame stack
    // Push the top-level function body as the first frame
    GeneratorFrame start = {function_body, 0};
    arrput(obj->generator.frames, start);

    env_retain(closure);
    return obj;
}

Object *alloc_enum_definition(const char *name, int variant_count)
{
    Object *obj = malloc(sizeof(Object));
    obj->type = OBJ_ENUM;
    obj->refcount = 1;
    obj->next = NULL;

    obj->enum_definition.name = strdup(name);
    obj->enum_definition.variant_count = variant_count;
    obj->enum_definition.variants = calloc(variant_count, sizeof(EnumVariantDef));

    return obj;
}

Object *alloc_enum_variant(const char *enum_name, EnumVariantDef *variant, Value *values)
{
    Object *obj = malloc(sizeof(Object));
    obj->type = OBJ_ENUM_VARIANT;
    obj->refcount = 1;
    obj->next = NULL;

    obj->enum_variant.enum_name = strdup(enum_name);
    obj->enum_variant.variant = variant;

    int fc = variant->field_count;
    obj->enum_variant.values = malloc(sizeof(Value) * fc);
    for (int i = 0; i < fc; i++)
    {
        obj->enum_variant.values[i] = values[i];
        if (values[i].type == VAL_OBJECT)
            retain(values[i].object);
    }

    return obj;
}

void object_set_property(Value object, Value key, Value value)
{
    if (object.type != VAL_OBJECT)
    {
        fprintf(stderr, "Cannot assign property to non-object.\n");
        exit(1);
    }

    Object *obj = object.object;

    // Handle array index assignment
    if (obj->type == OBJ_ARRAY && key.type == VAL_NUMBER)
    {
        int index = (int)key.number;
        if (index < 0 || index >= obj->array.length)
        {
            fprintf(stderr, "Array index out of bounds: %d\n", index);
            exit(1);
        }

        Value *slot = &obj->array.elements[index];
        if (slot->type == VAL_OBJECT)
            release(slot->object);
        *slot = value;
        if (value.type == VAL_OBJECT)
            retain(value.object);
        return;
    }

    // Key must be a string
    if (key.type != VAL_OBJECT || key.object->type != OBJ_STRING)
    {
        fprintf(stderr, "Property key must be a string.\n");
        exit(1);
    }

    const char *key_str = key.object->string.chars;

    // Allow properties on OBJ_OBJECT and OBJ_FUNCTION
    if (obj->type == OBJ_OBJECT)
    {
        int idx = shgeti(obj->object.table, key_str);
        if (idx >= 0 && obj->object.table[idx].value.type == VAL_OBJECT)
            release(obj->object.table[idx].value.object);

        shput(obj->object.table, key_str, value);
        if (value.type == VAL_OBJECT)
            retain(value.object);
        return;
    }

    fprintf(stderr, "Cannot assign property on this type.\n");
    exit(1);
}

Value object_get_property(Value object, Value key)
{
    if (object.type != VAL_OBJECT)
    {
        fprintf(stderr, "Cannot access property on non-object.\n");
        exit(1);
    }

    Object *obj = object.object;

    // Array index access
    if (obj->type == OBJ_ARRAY && key.type == VAL_NUMBER)
    {
        int index = (int)key.number;
        if (index < 0 || index >= obj->array.length)
        {
            fprintf(stderr, "Array index out of bounds: %d\n", index);
            exit(1);
        }
        return obj->array.elements[index];
    }

    // Key must be a string
    if (key.type != VAL_OBJECT || key.object->type != OBJ_STRING)
    {
        fprintf(stderr, "Property key must be a string.\n");
        exit(1);
    }

    const char *key_str = key.object->string.chars;

    // Allow properties on OBJ_OBJECT and OBJ_FUNCTION
    if (obj->type == OBJ_OBJECT)
    {
        if (shgeti(obj->object.table, key_str) >= 0)
            return shget(obj->object.table, key_str);
    }

    return make_null_value();
}

Value object_get_property_with_prototype(Interpreter *interp, Value object, Value key)
{
    /* Ensure the base value is an object */
    if (object.type != VAL_OBJECT)
    {
        fprintf(stderr, "Cannot access property on non-object value.\n");
        exit(1);
    }

    Object *obj = object.object;

    if (obj->type == OBJ_ARRAY && key.type == VAL_NUMBER)
    {
        int index = (int)key.number;
        if (index < 0 || index >= obj->array.length)
        {
            fprintf(stderr, "Array index out of bounds: %d\n", index);
            exit(1);
        }
        return obj->array.elements[index];
    }

    if (key.type != VAL_OBJECT || key.object->type != OBJ_STRING)
    {
        fprintf(stderr, "Property key must be a string.\n");
        exit(1);
    }

    const char *key_str = key.object->string.chars;

    if (obj->type == OBJ_OBJECT)
    {
        if (shgeti(obj->object.table, key_str) >= 0)
            return shget(obj->object.table, key_str);
    }

    Object *proto = NULL;

    switch (obj->type)
    {
    case OBJ_OBJECT:
        proto = interp->object_proto;
        break;
    case OBJ_ARRAY:
        proto = interp->array_proto;
        break;
    case OBJ_STRING:
        proto = interp->string_proto;
        break;
    case OBJ_GENERATOR:
        proto = interp->generator_proto;
        break;
    default:
        return make_null_value(); /* No prototype for others */
    }

    if (proto && shgeti(proto->object.table, key_str) >= 0)
        return shget(proto->object.table, key_str);

    /* Not found */
    return make_null_value();
}

void free_object(Object *obj)
{
    switch (obj->type)
    {
    case OBJ_STRING:
        free(obj->string.chars);
        break;

    case OBJ_ARRAY:
        for (int i = 0; i < obj->array.length; ++i)
        {
            if (obj->array.elements[i].type == VAL_OBJECT)
                release(obj->array.elements[i].object);
        }
        free(obj->array.elements);
        break;

    case OBJ_FUNCTION:
        free(obj->function.name);
        for (int i = 0; i < obj->function.param_count; i++)
            free(obj->function.parameters[i]);
        free(obj->function.parameters);
        env_release(obj->function.closure); // drop closure ref
        break;

    case OBJ_OBJECT:
        for (int i = 0; i < shlen(obj->object.table); i++)
        {
            ValueEntry entry = obj->object.table[i];

            /* Release value if needed */
            if (entry.value.type == VAL_OBJECT)
                release(entry.value.object);

            /* Free the key (stb_ds duplicates keys when STB_DS_STRING_KEY is set) */
            free(entry.key);
        }
        shfree(obj->object.table);
        break;
    case OBJ_ENUM:
        free(obj->enum_definition.name);
        for (int i = 0; i < obj->enum_definition.variant_count; i++)
        {
            free(obj->enum_definition.variants[i].name);
            for (int f = 0; f < obj->enum_definition.variants[i].field_count; f++)
            {
                free(obj->enum_definition.variants[i].field_names[f]);
            }
            free(obj->enum_definition.variants[i].field_names);
        }
        free(obj->enum_definition.variants);
        break;

    case OBJ_ENUM_VARIANT:
        free(obj->enum_variant.enum_name);
        for (int i = 0; i < obj->enum_variant.variant->field_count; i++)
        {
            if (obj->enum_variant.values[i].type == VAL_OBJECT)
                release(obj->enum_variant.values[i].object);
        }
        free(obj->enum_variant.values);
        /* Do not free obj->enum_variant.variant — it belongs to the enum_def */
        break;

    default:
        break;
    }

    free(obj);
}

bool is_object_type(Value value, ObjectType type)
{
    return value.type == VAL_OBJECT && value.object && value.object->type == type;
}
