#include <stdio.h>
#include <stdlib.h>
#include "lexer/lexer.h"      // Update path if needed
#include "lexer/token_type.h" // Your enum and Token struct
#include "utils/utils.h"

int main()
{
    char *source = read_file("test/lexer/main.rufy");

    int token_count = 0;
    Token *tokens = lexer_tokenize(source, "test/lexer/main.rufy", &token_count);

    for (int i = 0; i < token_count; i++)
    {
        Token token = tokens[i];
        printf("Token %d: type=%d, text='%.*s', line=%d\n", i, token.type, token.length, token.start, token.line);
    }

    free(tokens);
    free(source);
    return 0;
}
