#ifndef MEMORY_H
#define MEMORY_H

#include "object.h" /* Object forward + retain/release users */
#include "environment.h"

/* Simple intrusive refcount API for heap Objects */
void retain(Object *obj);
void release(Object *obj);
void env_retain(Environment *env);
void env_release(Environment *env);

#endif /* MEMORY_H */
