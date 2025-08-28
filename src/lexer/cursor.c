#include <stdbool.h>
#include "lexer/cursor.h"

void cursor_init(Cursor *cursor, const char *source)
{
    cursor->start = source;
    cursor->current = source;
    cursor->line = 1;
}

char cursor_peek(Cursor *cursor)
{
    return *cursor->current; /* returns '\0' at end */
}

bool cursor_is_at_end(Cursor *cursor)
{
    return *cursor->current == '\0';
}

char cursor_advance(Cursor *cursor)
{
    if (cursor_is_at_end(cursor))
        return '\0';
    if (cursor_peek(cursor) == '\n')
        cursor->line++;
    return *cursor->current++;
}

void cursor_mark_start(Cursor *cursor)
{
    cursor->start = cursor->current;
}

bool cursor_match(Cursor *cursor, char expected)
{
    if (*cursor->current == expected)
    {
        (void)cursor_advance(cursor);
        return true;
    }
    return false;
}