#ifndef VALUE_H
#define VALUE_H

#include <stdbool.h>

/* Forward declarations */
typedef struct Object Object;
typedef struct Interpreter Interpreter;

/* Immediate/tagged value */
typedef enum
{
    VAL_NONE,
    VAL_NULL,
    VAL_BOOL,
    VAL_NUMBER,
    VAL_OBJECT,
} ValueType;

typedef struct Value Value;

/* Native C function signature */
typedef Value (*NativeFn)(Interpreter *interpreter, Value *self_value, Value *args, int arg_count);

/* Runtime value */
struct Value
{
    ValueType type;
    union
    {
        bool boolean;
        double number;
        Object *object;
    };
};

/* String-keyed hashtable entry used by objects */
typedef struct
{
    char *key;
    Value value;
} ValueEntry;

/* Constructors */
Value make_null_value(void);
Value make_none_value(void);
Value make_bool_value(bool value);
Value make_number_value(double value);
Value make_string_value(const char *text);
Value make_object_value(Object *obj);
Value make_native_value(const char *name, NativeFn fn);

/* Type checks (fast path helpers) */
bool is_string_value(Value value);
bool is_number_value(Value value);
bool is_null_value(Value value);
bool is_bool_value(Value value);
bool is_array_value(Value value);
bool is_function_value(Value value);
bool is_object_value(Value value);

#endif /* VALUE_H */
