#ifndef STDLIB_CORE_H
#define STDLIB_CORE__H

#include <stdbool.h>
#include <string.h> // For strcmp
#include "memory/value.h"
#include "interpreter/interpreter.h"

// Forward declaration of Interpreter
typedef struct Interpreter Interpreter;

// Function declarations
bool is_stdlib_path(const char *path);
void ensure_stdlib_registered(Interpreter *interp, const char *path);
void register_core(Interpreter *interp);

Value eval_code(Interpreter *interp, const char *source);

typedef struct
{
    const char *name;
    void (*register_fn)(Interpreter *);
} StdLibRegistration;

#endif // STDLIB_H
