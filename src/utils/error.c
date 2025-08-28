#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> /* isatty */

#include "utils/error_handler.h"

static int g_last_print_had_room_for_hint = 0;
static int g_last_frame_printed = 0;
static int g_pending_hint = 0;
static int g_use_color = -1; /* -1 = auto, 0 = no, 1 = yes */

static const char *stage_str(ErrorStage s)
{
    switch (s)
    {
    case ERR_STAGE_LEXER:
        return "lexer";
    case ERR_STAGE_PARSER:
        return "parser";
    case ERR_STAGE_INTERPRETER:
        return "interpreter";
    case ERR_STAGE_LINKER:
        return "linker";
    case ERR_STAGE_RUNTIME:
        return "runtime";
    default:
        return "unknown";
    }
}

static const char *type_str(ErrorType t)
{
    switch (t)
    {
    case ERR_TYPE_SYNTAX:
        return "SyntaxError";
    case ERR_TYPE_TYPE:
        return "TypeError";
    case ERR_TYPE_NAME:
        return "NameError";
    case ERR_TYPE_RUNTIME:
        return "RuntimeError";
    case ERR_TYPE_MEMORY:
        return "MemoryError";
    case ERR_TYPE_IO:
        return "IOError";
    case ERR_TYPE_LEXICAL:
        return "LexicalError";
    case ERR_TYPE_INTERNAL:
        return "InternalError";
    default:
        return "Error";
    }
}

static int term_supports_color(void)
{
    if (g_use_color >= 0)
        return g_use_color;
    const char *no = getenv("NO_COLOR");
    if (no && *no)
        return (g_use_color = 0);
    return (g_use_color = isatty(STDERR_FILENO) ? 1 : 0);
}

void error_set_force_color(bool on) { g_use_color = on ? 1 : 0; }
void error_set_disable_color(bool off) { g_use_color = off ? 0 : 1; }

static void print_color(const char *code)
{
    if (term_supports_color())
        fputs(code, stderr);
}

static void reset_color(void)
{
    if (term_supports_color())
        fputs("\x1b[0m", stderr);
}

static void vprintf_to_stderr(const char *fmt, va_list ap)
{
    vfprintf(stderr, fmt, ap);
}

/* Extracts the text of the given 1-based line. Returns byte start & length. */
static int slice_line(const char *src, size_t len, int line1, size_t *out_start, size_t *out_len)
{
    if (!src || !len || line1 <= 0)
        return 0;

    size_t i = 0, line = 1, start = 0;
    while (i < len && line < (size_t)line1)
    {
        if (src[i++] == '\n')
        {
            line++;
            start = i;
        }
    }
    if (line != (size_t)line1)
        return 0;

    size_t j = start;
    while (j < len && src[j] != '\n' && src[j] != '\r')
        j++;

    *out_start = start;
    *out_len = j - start;
    return 1;
}

static void print_gutter_num(int n, int width)
{
    fprintf(stderr, "%*d | ", width, n);
}

static void print_gutter_bar(int width)
{
    fprintf(stderr, "%*s | ", width, "");
}

/* Best-effort visual column clamp inside [1, line_len+1] */
static int clamp_column(int col, int line_len)
{
    if (col < 1)
        return 1;
    if (col > line_len + 1)
        return line_len + 1;
    return col;
}

int error_compute_linecol(const char *src, size_t len, size_t byte_offset,
                          int *out_line, int *out_col)
{
    if (!src || byte_offset > len)
        return 0;

    int line = 1, col = 1;
    for (size_t i = 0; i < byte_offset; ++i)
    {
        if (src[i] == '\n')
        {
            line++;
            col = 1;
        }
        else if (src[i] == '\r')
        { /* ignore */
        }
        else
        {
            col++;
        }
    }

    if (out_line)
        *out_line = line;
    if (out_col)
        *out_col = col;
    return 1;
}

static void print_code_frame(const ErrorSite *s)
{
    size_t start, len;
    if (!slice_line(s->source, s->source_len, s->line, &start, &len))
        return;

    /* optional surrounding context lines */
    size_t prev_start, prev_len, next_start, next_len;
    int have_prev = slice_line(s->source, s->source_len, s->line - 1, &prev_start, &prev_len);
    int have_next = slice_line(s->source, s->source_len, s->line + 1, &next_start, &next_len);

    /* gutter width from max line number shown */
    int max_line = s->line + (have_next ? 1 : 0);
    int gutter = 1;
    for (int t = max_line; t; t /= 10)
        gutter++;

    print_gutter_bar(gutter);
    fputs("\n", stderr);

    if (have_prev)
    {
        print_gutter_num(s->line - 1, gutter);
        fwrite(s->source + prev_start, 1, prev_len, stderr);
        fputc('\n', stderr);
    }

    print_gutter_num(s->line, gutter);
    fwrite(s->source + start, 1, len, stderr);
    fputc('\n', stderr);

    /* marker line */
    print_gutter_bar(gutter);
    {
        int col = clamp_column(s->column, (int)len);
        int span = s->span <= 0 ? 1 : s->span;
        if (col > 1)
            fprintf(stderr, "%*s", col - 1, "");
        print_color("\x1b[31m"); /* red */
        for (int i = 0; i < span && (col - 1 + i) < (int)len + 1; i++)
            fputc('~', stderr);
        reset_color();
        fputc('\n', stderr);
    }

    if (have_next)
    {
        print_gutter_num(s->line + 1, gutter);
        fwrite(s->source + next_start, 1, next_len, stderr);
        fputc('\n', stderr);
    }

    g_last_frame_printed = 1;
}

static void print_header(const ErrorSite *s, const char *msg, va_list ap)
{
    if (s->filename && *s->filename)
        fprintf(stderr, "%s:%d:%d: ", s->filename, s->line, s->column);
    else
        fprintf(stderr, "%d:%d: ", s->line, s->column);

    print_color("\x1b[31;1m"); /* bold red */
    fputs("error", stderr);
    reset_color();

    fprintf(stderr, " [%s/%s]: ", stage_str(s->stage), type_str(s->type));
    vprintf_to_stderr(msg, ap);
    fputc('\n', stderr);
}

int error_reportv(const ErrorSite *site, const char *fmt, va_list ap)
{
    if (!site || !site->source || site->line <= 0 || site->column <= 0)
        return 0;

    g_last_print_had_room_for_hint = 0;
    g_last_frame_printed = 0;
    g_pending_hint = 0;

    print_header(site, fmt, ap);
    print_code_frame(site);

    /* a blank line after the code frame makes room for hint() */
    g_last_print_had_room_for_hint = 1;
    return 1;
}

int error_report(const ErrorSite *site, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = error_reportv(site, fmt, ap);
    va_end(ap);
    return r;
}

void error_add_hint(const char *hint_fmt, ...)
{
    if (!g_last_print_had_room_for_hint)
        return;

    va_list ap;
    va_start(ap, hint_fmt);
    print_color("\x1b[34m"); /* blue */
    fputs("help: ", stderr);
    reset_color();
    vprintf_to_stderr(hint_fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
    g_pending_hint = 0;
}