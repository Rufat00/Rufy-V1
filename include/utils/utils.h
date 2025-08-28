#ifndef UTILS_H
#define UTILS_H

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Character helpers that mirror <ctype.h> but keep signatures explicit. */
bool is_alpha(char c);
bool is_digit(char c);

/* String utilities. Caller owns returned memory. */
char *concat(const char *s1, const char *s2);

/* File utilities. Caller owns returned buffer from read_file. */
char *read_file(const char *filename);
bool file_exists(const char *path);

/* Portable fallbacks for strndup/strdup if missing. */
#ifndef HAVE_STRNDUP
char *strndup(const char *s, size_t n);
#endif

#ifndef HAVE_STRDUP
char *strdup(const char *s);
#endif

#endif /* UTILS_H */