#ifndef ERROR_H
#define ERROR_H

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>

/* Error origin (compiler/VM stage). */
typedef enum
{
    ERR_STAGE_LEXER,
    ERR_STAGE_PARSER,
    ERR_STAGE_INTERPRETER,
    ERR_STAGE_LINKER,
    ERR_STAGE_RUNTIME
} ErrorStage;

/* Error category/kind. */
typedef enum
{
    ERR_TYPE_SYNTAX,
    ERR_TYPE_TYPE,
    ERR_TYPE_NAME,
    ERR_TYPE_RUNTIME,
    ERR_TYPE_MEMORY,
    ERR_TYPE_IO,
    ERR_TYPE_LEXICAL,
    ERR_TYPE_INTERNAL
} ErrorType;

/* Source location and context for building a code frame. */
typedef struct
{
    const char *filename; /* optional, may be NULL */
    const char *source;   /* full source buffer (UTF-8), required for code frame */
    size_t source_len;
    int line;   /* 1-based */
    int column; /* 1-based visual column (best effort) */
    int span;   /* columns to highlight (>=1, clamped internally) */
    ErrorStage stage;
    ErrorType type;
} ErrorSite;

/* Print a formatted error with a code frame to stderr. */
int error_report(const ErrorSite *site, const char *fmt, ...);

/* va_list variant of error_report (useful for wrappers). */
int error_reportv(const ErrorSite *site, const char *fmt, va_list ap);

/* Compute (line, column) from a byte offset. Returns 1 on success. */
int error_compute_linecol(const char *src, size_t len, size_t byte_offset,
                          int *out_line, int *out_col);

/* Optional follow-up hint: prints a "help: ..." line. */
void error_add_hint(const char *hint_fmt, ...);

/* Output styling toggles. */
void error_set_force_color(bool on);
void error_set_disable_color(bool off);

#endif /* ERROR_H */