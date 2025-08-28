#ifndef LINKER_H
#define LINKER_H

#include "parser/ast.h"

typedef struct
{
    char *source;
    char *path;
    ASTNode *ast;
} LinkedFile;

typedef struct
{
    LinkedFile **files;
    int count;
    int capacity;
    char *entry_path;
} LinkedProgram;

LinkedProgram *link_program(const char *entry_path);
ASTNode *find_ast_by_path(LinkedProgram *program, const char *path);
void free_linked_program(LinkedProgram *program);
char *resolve_import_path(const char *base_file, const char *import_path);

#endif // LINKER_H
