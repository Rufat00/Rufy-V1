#ifndef INTERPRETER_H
#define INTERPRETER_H

#include <stdbool.h>

#include "utils/error_handler.h"
#include "parser/ast.h"
#include "memory/value.h"
#include "memory/environment.h"
#include "linker.h"

// Forward declare prototypes
struct Object;

typedef struct Interpreter
{
    Environment *globals;
    Environment *current_env;

    LinkedProgram *linked_program;
    const char *current_file;

    ValueEntry *loaded_modules;

    // Core prototypes shared across all instances
    struct Object *object_proto;
    struct Object *string_proto;
    struct Object *array_proto;
    struct Object *function_proto;
    struct Object *generator_proto;

    Object *current_generator;

    bool is_returning;
    bool is_breaking;
    bool is_continuing;

    Value return_value;
} Interpreter;

/* Lifecycle */
Interpreter *new_interpreter(void);
void free_interpreter(Interpreter *interpreter);
void initialize_interpreter(Interpreter *interpreter, const char *entry_path);

/* Module execution */
Value execute_module(Interpreter *interpreter, const char *path);

/* ---------- Runtime error helpers (location-aware) ----------
 * Use these from anywhere at runtime to report with a code frame.
 * They mirror parser_error(Token, msg) but are stage-tagged as runtime.
 */
// void runtime_error_token(ErrorType type, Token token, const char *fmt, ...);
void runtime_error_node(ErrorType type, struct ASTNode *node, const char *fmt, ...);

#endif /* INTERPRETER_H */
