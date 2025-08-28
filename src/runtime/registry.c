#include "interpreter/interpreter.h"
#include "runtime/stdlib_core.h"

#include <stdbool.h>

extern void register_std_io(Interpreter *);
// extern void register_std_fs(Interpreter *);
static const char *builtin_stdlibs[] = {
    "std/io",
    "std/fs",
    "std/math",
    NULL};

bool is_stdlib_path(const char *path)
{
    for (int i = 0; builtin_stdlibs[i] != NULL; i++)
    {
        if (strcmp(builtin_stdlibs[i], path) == 0)
            return true;
    }
    return false;
}

static const StdLibRegistration standard_libraries[] = {
    {"std/io", register_std_io},
    // {"std/fs", register_std_fs},
    {NULL, NULL}, // terminator
};

void ensure_stdlib_registered(Interpreter *interp, const char *path)
{
    for (int i = 0; standard_libraries[i].name != NULL; i++)
    {
        if (strcmp(standard_libraries[i].name, path) == 0)
        {
            standard_libraries[i].register_fn(interp);
            return;
        }
    }
}
