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

int main()
{
    const char *entry_path = "test/interpreter/main.rufy";

    Interpreter *interp = new_interpreter();

    initialize_interpreter(interp, entry_path);

    execute_module(interp, entry_path);

    free_interpreter(interp);
    return 0;
}
