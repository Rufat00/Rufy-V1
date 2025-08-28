#include "runtime/prototype.h"
#include "interpreter/interpreter.h"

extern void init_generator_prototype(Interpreter *interp);
extern void init_array_prototype(Interpreter *interp);

void init_all_prototypes(Interpreter *interp)
{
    init_array_prototype(interp);
    // init_string_prototype(interp);
    // init_function_prototype(interp);
    init_generator_prototype(interp);
}
