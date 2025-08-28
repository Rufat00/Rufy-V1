#ifndef PROTOTYPE_H
#define PROTOTYPE_H

#include "interpreter/interpreter.h"

/*
 * Each prototype type (Array, String, Function, Generator, etc.)
 * has its own init_<type>_prototype() function implemented
 * in runtime/prototype/<type>.c
 *
 * These functions attach native methods and properties to the prototype object
 * and store a reference in the Interpreter struct (e.g. interp->array_proto).
 *
 * All prototypes are initialized via init_all_prototypes() in prototype.c
 * and should be called early in initialize_interpreter().
 */

// Core built-in prototypes
void init_array_prototype(Interpreter *interp);
void init_string_prototype(Interpreter *interp);
void init_function_prototype(Interpreter *interp);
void init_generator_prototype(Interpreter *interp);

// Master initializer
void init_all_prototypes(Interpreter *interp);

#endif // PROTOTYPE_H
