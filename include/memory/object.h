#ifndef OBJECT_H
#define OBJECT_H

#include <stdbool.h>
#include "value.h" /* uses Value / ValueEntry */
#include "environment.h"
#include "parser/ast.h"

/* Forward declarations to avoid heavy includes */
typedef struct Interpreter Interpreter;

/* Heap-allocated runtime object kinds */
typedef enum
{
    OBJ_STRING,
    OBJ_ARRAY,
    OBJ_OBJECT,
    OBJ_FUNCTION,
    OBJ_NATIVE,
    OBJ_GENERATOR,
    OBJ_ENUM,         /* Enum type object */
    OBJ_ENUM_VARIANT, /* Runtime variant instance */
    OBJ_CLASS,
    OBJ_INSTANCE
} ObjectType;

typedef struct Object Object;

typedef struct
{
    char *name;         /* Variant name */
    char **field_names; /* Optional field names */
    int field_count;
} EnumVariantDef;

typedef struct
{
    ASTNode *block; // current block AST node
    int index;      // statement index inside block
} GeneratorFrame;

/* Generic heap object with intrusive refcount and kind-specific payload */
struct Object
{
    ObjectType type;
    int refcount;
    Object *next; /* optional intrusive list hook */

    union
    {
        struct
        {
            char *chars;
            int length;
        } string;

        struct
        {
            struct Value *elements;
            int length;
        } array;

        struct
        {
            ValueEntry *table;
        } object; /* string-keyed hash table */

        struct
        {
            char *name;         // Function name ("" or NULL if anonymous)
            char **parameters;  // Parameter names
            ASTNode **defaults; // Default expressions (NULL if no default)
            int param_count;
            ASTNode *body;        // Function body (block)
            Environment *closure; // Captured environment
            bool is_generator;    // True if contains yield
        } function;

        // NATIVE FUNCTION
        struct
        {
            char *name; // For debugging
            NativeFn function;
        } native;

        // GENERATOR
        struct
        {
            ASTNode *function_body;
            char **parameters;
            ASTNode **defaults;
            int param_count;
            Environment *closure;

            GeneratorFrame *frames; // dynamic array (stb_ds)
            bool done;
            Value current;
        } generator;

        struct
        {
            char *name; /* Enum name */
            EnumVariantDef *variants;
            int variant_count;
        } enum_definition;

        struct
        {
            char *enum_name;         /* Name of the parent enum (for printing) */
            EnumVariantDef *variant; /* Pointer to variant definition inside OBJ_ENUM */
            Value *values;           /* Runtime field values */
        } enum_variant;
    };
};

/* Allocators */
Object *alloc_string(const char *text);
Object *alloc_array(int count);
Object *alloc_object(void);
Object *alloc_function(const char *name, char **parameters, ASTNode **defaults, int param_count, ASTNode *body, Environment *closure, bool is_generator);
Object *alloc_enum_definition(const char *name, int variant_count);
Object *alloc_enum_variant(const char *enum_name, EnumVariantDef *variant, Value *values);
Object *alloc_native(const char *name, struct Value (*fn)(Interpreter *, struct Value *, struct Value *, int));
Object *alloc_generator(ASTNode *function_body, char **parameters, ASTNode **defaults, int param_count, Environment *closure);
Object *alloc_class(const char *name, Object *superclass);
Object *alloc_instance(Object *klass);

/* Utilities */
bool is_object_type(struct Value value, ObjectType type);
struct Value object_get_property(struct Value object, struct Value key);
struct Value object_get_property_with_prototype(Interpreter *interp, struct Value object, struct Value key);
void object_set_property(struct Value object, struct Value key, struct Value value);
void free_object(Object *obj);

#endif /* OBJECT_H */
