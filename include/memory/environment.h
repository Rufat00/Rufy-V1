#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include "memory/value.h"

typedef struct
{
    Value value;
    bool is_constant;
} Binding;

typedef struct
{
    char *key;
    Binding value;
} BindingEntry;

/* Lexical environment holding name->Value bindings. */
typedef struct Environment
{
    struct Environment *parent;
    BindingEntry *table; /* stb_ds hash table */

    int refcount;
} Environment;

Environment *new_environment(Environment *parent);
void free_environment(Environment *env);

void env_define(Environment *env, const char *name, Value value);
void env_define_extended(Environment *env, const char *name, Value value, bool is_const);
bool env_set(Environment *env, const char *name, Value value);
bool env_get(Environment *env, const char *name, Value *out);
bool env_check_is_constant(Environment *env, const char *name);

#endif /* ENVIRONMENT_H */
