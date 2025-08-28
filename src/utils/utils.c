#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_DS_IMPLEMENTATION
#include "vendor/stb_ds.h"

#include "utils/utils.h"

bool is_alpha(char c)
{
    return isalpha((unsigned char)c) || c == '_';
}

bool is_digit(char c)
{
    return isdigit((unsigned char)c);
}

char *concat(const char *s1, const char *s2)
{
    size_t n1 = strlen(s1);
    size_t n2 = strlen(s2);
    char *result = (char *)malloc(n1 + n2 + 1);
    if (!result)
        return NULL;
    memcpy(result, s1, n1);
    memcpy(result + n1, s2, n2 + 1);
    return result;
}

char *read_file(const char *filename)
{
    FILE *file = fopen(filename, "rb");
    if (!file)
    {
        fprintf(stderr, "Error: could not open %s\n", filename);
        exit(1);
    }

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return NULL;
    }
    long length = ftell(file);
    rewind(file);

    char *buffer = (char *)malloc((size_t)length + 1u);
    if (!buffer)
    {
        fprintf(stderr, "Error: out of memory\n");
        fclose(file);
        exit(1);
    }

    size_t readn = fread(buffer, 1, (size_t)length, file);
    buffer[readn] = '\0';
    fclose(file);
    return buffer;
}

bool file_exists(const char *path)
{
    FILE *f = fopen(path, "r");
    if (f)
    {
        fclose(f);
        return true;
    }
    return false;
}

#ifndef HAVE_STRNDUP
#include <stddef.h>
char *strndup(const char *s, size_t n)
{
    char *dup = (char *)malloc(n + 1);
    if (!dup)
        return NULL;
    memcpy(dup, s, n);
    dup[n] = '\0';
    return dup;
}
#endif

#ifndef HAVE_STRDUP
char *strdup(const char *s)
{
    return strndup(s, strlen(s));
}
#endif