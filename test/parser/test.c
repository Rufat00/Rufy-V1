#include <stdio.h>
#include <stdlib.h>
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "parser/ast.h"
#include "utils/utils.h"

#define AST_PRINTER_IMPLEMENTATION
#include "./ast_printer.c"

int main()
{
    char *source = read_file("test/parser/main.rufy");

    int token_count = 0;
    Token *tokens = lexer_tokenize(source, "test/parser/main.rufy", &token_count);

    Parser parser = {0};
    parser.tokens = tokens;

    ASTNode *program = parse_program(&parser);

    FILE *f = fopen("test/parser/ast_dump.txt", "w");
    if (f)
    {
        print_ast(f, program, 0);
        fclose(f);
        printf("AST written to ast_dump.txt\n");
    }
    else
    {
        fprintf(stderr, "Failed to open file for writing.\n");
    }

    free(tokens);
    free(program);
    return 0;
}
