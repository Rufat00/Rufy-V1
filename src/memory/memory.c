#include "memory/memory.h"
#include "memory/object.h"
#include "memory/environment.h"
#include <stdio.h>

void retain(Object *obj)
{
    if (obj == NULL)
        return;
    obj->refcount++;
#ifdef DEBUG_GC
    printf("[retain] %p → refcount = %d\n", (void *)obj, obj->refcount);
#endif
}

void release(Object *obj)
{
    if (obj == NULL)
        return;
    obj->refcount--;
#ifdef DEBUG_GC
    printf("[release] %p → refcount = %d\n", (void *)obj, obj->refcount);
#endif
    if (obj->refcount <= 0)
    {
#ifdef DEBUG_GC
        printf("[free] %p\n", (void *)obj);
#endif
        free_object(obj);
    }
}

void env_retain(Environment *env)
{
    if (!env)
        return;
    env->refcount++;
}

void env_release(Environment *env)
{
    if (!env)
        return;
    env->refcount--;
    if (env->refcount <= 0)
    {
        free_environment(env); // your existing env cleanup
    }
}
