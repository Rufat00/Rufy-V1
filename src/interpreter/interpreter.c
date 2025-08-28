#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "interpreter/interpreter.h"
#include "interpreter/statement_executor.h"
#include "memory/object.h"
#include "memory/value.h"
#include "memory/environment.h"
#include "memory/memory.h"
#include "parser/ast.h"
#include "linker.h"
#include "vendor/stb_ds.h"
#include "runtime/stdlib_core.h"
#include "utils/error_handler.h"
#include "runtime/prototype.h"

/* Error helpers implemented above. */
void runtime_error_node(ErrorType type, ASTNode *node, const char *fmt, ...)
{
    if (!node)
        return;

    Token tok = node->original_token;
    ErrorSite site;
    site.filename = tok.path;
    site.source = tok.file_source;
    site.source_len = tok.file_source ? (size_t)strlen(tok.file_source) : 0u;
    site.line = tok.line > 0 ? tok.line : 1;

    if (tok.file_source && tok.start)
    {
        size_t off = (size_t)(tok.start - tok.file_source);
        int col = 1;
        (void)error_compute_linecol(tok.file_source, site.source_len, off, NULL, &col);
        site.column = col;
    }
    else
    {
        site.column = 1;
    }

    site.span = tok.length > 0 ? tok.length : 1;
    site.stage = ERR_STAGE_RUNTIME;
    site.type = type;

    va_list ap;
    va_start(ap, fmt);
    (void)error_reportv(&site, fmt, ap);
    va_end(ap);
}

Interpreter *new_interpreter()
{
    Interpreter *interp = (Interpreter *)malloc(sizeof(Interpreter));
    interp->globals = new_environment(NULL);
    interp->current_env = interp->globals;

    interp->linked_program = NULL;
    interp->current_file = NULL;

    interp->loaded_modules = NULL;

    interp->object_proto = NULL;
    interp->string_proto = NULL;
    interp->array_proto = NULL;
    interp->function_proto = NULL;
    interp->generator_proto = NULL;

    interp->current_generator = NULL;

    interp->is_returning = false;
    interp->is_breaking = false;
    interp->is_continuing = false;

    interp->return_value = make_null_value();

    return interp;
}

void free_interpreter(Interpreter *interp)
{
    free_environment(interp->globals);
    for (int i = 0; i < shlen(interp->loaded_modules); i++)
    {
        release(interp->loaded_modules[i].value.object);
        free((char *)interp->loaded_modules[i].key);
    }
    shfree(interp->loaded_modules);

    release(interp->object_proto);
    release(interp->array_proto);
    release(interp->string_proto);
    release(interp->function_proto);

    free(interp);
}

void initialize_interpreter(Interpreter *interp, const char *entry_path)
{
    /* Shared prototype objects */
    interp->object_proto = alloc_object();
    interp->string_proto = alloc_object();
    interp->array_proto = alloc_object();
    interp->function_proto = alloc_object();
    interp->generator_proto = alloc_object();

    init_all_prototypes(interp);

    /* Core functions */
    register_core(interp);

    /* Link files */
    interp->linked_program = link_program(entry_path);
    interp->current_file = entry_path;
}

Value execute_module(Interpreter *interp, const char *path)
{
    /* Check if it's a known stdlib */
    if (is_stdlib_path(path))
    {
        ensure_stdlib_registered(interp, path);
    }

    /* Lookup cache after possible stdlib registration */
    Value cached = shget(interp->loaded_modules, path);
    if (cached.type != VAL_NONE)
        return cached;

    /* Load from linker */
    ASTNode *module_ast = find_ast_by_path(interp->linked_program, path);
    if (!module_ast)
    {
        /* No AST/token context here; fall back to a plain message. */
        fprintf(stderr, "Module '%s' not found.\n", path);
        exit(1);
    }

    Environment *module_env = new_environment(NULL);
    Environment *prev_env = interp->current_env;
    interp->current_env = module_env;

    for (int i = 0; i < module_ast->program.count; i++)
    {
        execute_statement(interp, module_ast->program.statements[i]);
    }

    interp->current_env = prev_env;

    Object *exports = alloc_object();

    for (int i = 0; i < module_ast->program.count; i++)
    {
        ASTNode *stmt = module_ast->program.statements[i];
        if (stmt->type == AST_NODE_EXPORT_DECLARATION)
        {
            ASTNode *decl = stmt->export_declaration.value;
            const char *name = NULL;

            if (decl->type == AST_NODE_VARIABLE_DECLARATION)
            {
                name = decl->variable_declaration.name;
            }
            else if (decl->type == AST_NODE_IDENTIFIER)
            {
                name = decl->identifier.name;
            }
            else
            {
                continue;
            }

            Value val;
            if (env_get(module_env, name, &val))
            {
                object_set_property(make_object_value(exports),
                                    make_string_value(name), val);
            }
            else
            {
                runtime_error_node(ERR_TYPE_NAME, decl,
                                   "Exported symbol '%s' not found in module '%s'",
                                   name, path);
                exit(1);
            }
        }
    }

    Value result = make_object_value(exports);
    shput(interp->loaded_modules, strdup(path), result);
    return result;
}
