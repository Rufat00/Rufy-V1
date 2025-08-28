#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "interpreter/interpreter.h"
#include "linker.h"
#include "lexer/token.h"
#include "parser/parser.h"
#include "memory/value.h"
#include "memory/object.h"

#include "vendor/stb_ds.h"

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        printf("No input file");
        return 1;
    }

    const char *entry_path = argv[1];

    Interpreter *interp = new_interpreter();

    initialize_interpreter(interp, entry_path);

    execute_module(interp, entry_path);

    free_interpreter(interp);
    return 0;
}
