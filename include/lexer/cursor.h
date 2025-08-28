#ifndef CURSOR_H
#define CURSOR_H

#include <stdbool.h>

/* Tracks scanning position within a source buffer. */
typedef struct
{
    const char *start;   /* start of current lexeme */
    const char *current; /* next character to read */
    int line;            /* 1-based line number */
} Cursor;

/* Initialize cursor for a new source buffer. */
void cursor_init(Cursor *cursor, const char *source);

/* Peek current character without advancing. Returns '\0' at end. */
char cursor_peek(Cursor *cursor);

/* Advance one character and return it. Returns '\0' at end. */
char cursor_advance(Cursor *cursor);

/* True if we've consumed the entire buffer. */
bool cursor_is_at_end(Cursor *cursor);

/* Mark the beginning of the current lexeme. */
void cursor_mark_start(Cursor *cursor);

/* Consume expected character if present. */
bool cursor_match(Cursor *cursor, char expected);

#endif /* CURSOR_H */