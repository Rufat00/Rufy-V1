#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "memory/environment.h"
#include "memory/memory.h"

#include "vendor/stb_ds.h"

Environment *new_environment(Environment *parent)
{
    Environment *env = malloc(sizeof(Environment));
    env->parent = parent;
    env->table = NULL; // starts empty
    env->refcount = 1;
    return env;
}

void free_environment(Environment *env)
{
    for (int i = 0; i < shlen(env->table); i++)
    {
        if (env->table[i].value.value.type == VAL_OBJECT)
            release(env->table[i].value.value.object);

        free(env->table[i].key);
    }

    shfree(env->table);
    free(env);
}

void env_define(Environment *env, const char *name, Value value)
{
    Binding b = {.value = value, .is_constant = false};
    shput(env->table, strdup(name), b);
    if (value.type == VAL_OBJECT)
    {
        retain(value.object);
    }
}

void env_define_extended(Environment *env, const char *name, Value value, bool is_const)
{
    Binding b = {.value = value, .is_constant = is_const};
    shput(env->table, strdup(name), b);
    if (value.type == VAL_OBJECT)
        retain(value.object);
}

bool env_set(Environment *env, const char *name, Value value)
{
    for (Environment *e = env; e != NULL; e = e->parent)
    {
        int index = shgeti(e->table, name);
        if (index >= 0)
        {
            Binding *slot = &e->table[index].value;

            if (slot->is_constant)
            {
                fprintf(stderr, "Cannot reassign constant '%s'\n", name);
                return false;
            }

            // release old value if it's an object
            if (slot->value.type == VAL_OBJECT)
                release(slot->value.object);

            slot->value = value;

            if (value.type == VAL_OBJECT)
                retain(value.object);

            return true;
        }
    }
    return false;
}

bool env_get(Environment *env, const char *name, Value *out)
{
    for (Environment *e = env; e != NULL; e = e->parent)
    {
        int index = shgeti(e->table, name);
        if (index >= 0)
        {
            *out = e->table[index].value.value;
            return true;
        }
    }
    return false;
}

bool env_check_is_constant(Environment *env, const char *name)
{
    for (Environment *e = env; e != NULL; e = e->parent)
    {
        int index = shgeti(e->table, name);
        if (index >= 0)
        {
            return e->table[index].value.is_constant;
        }
    }
    return false;
}