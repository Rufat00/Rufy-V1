#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "linker.h"
#include "utils/utils.h"
#include "lexer/token.h"
#include "lexer/token_type.h"
#include "parser/parser.h"
#include "lexer/lexer.h"

static void ensure_capacity(LinkedProgram *program)
{
    if (program->count >= program->capacity)
    {
        program->capacity = program->capacity == 0 ? 8 : program->capacity * 2;
        program->files = realloc(program->files, sizeof(LinkedFile *) * program->capacity);
    }
}

static bool is_already_linked(LinkedProgram *program, const char *path)
{
    for (int i = 0; i < program->count; i++)
    {
        if (strcmp(program->files[i]->path, path) == 0)
        {
            return true;
        }
    }
    return false;
}

char *resolve_import_path(const char *base_file, const char *import_path)
{
    // Case: std module
    if (strncmp(import_path, "std/", 4) == 0)
        return strdup(import_path); // Special key — std resolver handles it

    // Case: relative path ("./utils", "../foo", etc)
    if (import_path[0] == '.' || strchr(import_path, '/') == NULL)
    {
        // Same as before (relative to base file directory)
        char *last_slash = strrchr(base_file, '/');
        if (!last_slash)
            return strdup(import_path);

        size_t dir_len = last_slash - base_file + 1;
        size_t import_len = strlen(import_path);

        char *result = malloc(dir_len + import_len + 6); // ".rufy\0"
        strncpy(result, base_file, dir_len);
        strcpy(result + dir_len, import_path);

        if (!strchr(import_path, '.'))
            strcat(result, ".rufy");

        return result;
    }

    // Case: rufy_modules resolution
    // e.g., "discord_api/foo" → rufy_modules/discord_api/foo.rufy or .../foo/main.rufy
    char *prefix = "rufy_modules/";
    char *full_path = malloc(strlen(prefix) + strlen(import_path) + 20); // 20 = extra room
    sprintf(full_path, "%s%s", prefix, import_path);

    // Try direct .rufy file first
    char *file_path = malloc(strlen(full_path) + 6); // + ".rufy"
    sprintf(file_path, "%s.rufy", full_path);
    if (file_exists(file_path))
    {
        free(full_path);
        return file_path;
    }

    // Try as folder with main.rufy inside
    char *main_path = malloc(strlen(full_path) + 11); // + "/main.rufy"
    sprintf(main_path, "%s/main.rufy", full_path);
    free(full_path);

    if (file_exists(main_path))
    {
        free(file_path);
        return main_path;
    }

    // Fallback — return default path anyway (will error later)
    return file_path;
}

static void link_file_recursive(LinkedProgram *program, const char *path)
{
    if (strncmp(path, "std/", 4) == 0)
        return;

    if (is_already_linked(program, path))
        return;

    char *source = read_file(path);
    int token_count;
    Token *tokens = lexer_tokenize(source, path, &token_count);

    Parser parser = {
        .tokens = tokens,
        .yield_encountered = false};
    ASTNode *ast = parse_program(&parser);

    // Add to program
    LinkedFile *file = malloc(sizeof(LinkedFile));
    file->path = strdup(path);
    file->ast = ast;
    file->source = source;
    ensure_capacity(program);
    program->files[program->count++] = file;

    // Recurse into imports
    for (int i = 0; i < ast->program.count; i++)
    {
        ASTNode *stmt = ast->program.statements[i];
        if (stmt->type == AST_NODE_IMPORT_DECLARATION)
        {
            char *resolved = resolve_import_path(path, stmt->import_declaration.module_path);
            link_file_recursive(program, resolved);
            free(resolved);
        }
    }
}

LinkedProgram *link_program(const char *entry_path)
{
    LinkedProgram *program = malloc(sizeof(LinkedProgram));
    program->files = NULL;
    program->count = 0;
    program->capacity = 0;
    program->entry_path = strdup(entry_path);

    link_file_recursive(program, entry_path);
    return program;
}

ASTNode *find_ast_by_path(LinkedProgram *program, const char *path)
{
    for (int i = 0; i < program->count; ++i)
    {
        if (strcmp(program->files[i]->path, path) == 0)
            return program->files[i]->ast;
    }
    return NULL;
}

void free_linked_program(LinkedProgram *program)
{
    for (int i = 0; i < program->count; ++i)
    {
        free(program->files[i]->path);
        free(program->files[i]->source);
        free(program->files[i]);
    }
    free(program->files);
    free(program->entry_path);
    free(program);
}
