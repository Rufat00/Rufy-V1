# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -std=gnu99 -Iinclude
LDFLAGS = -lm
DEBUGFLAGS = -g

UTILS_SRC = src/utils/utils.c

# Source directories
LEXER_SRC = src/lexer/lexer.c src/lexer/cursor.c
PARSER_SRC = src/parser/parser.c src/parser/expression_handler.c src/parser/statement_handler.c src/parser/declaration_handler.c $(wildcard src/parser/parts/*.c)
INTERPRETER_SRC = \
    src/interpreter/interpreter.c \
    src/interpreter/expression_evaluator.c \
	src/interpreter/declaration_executor.c \
	$(wildcard src/interpreter/parts/*.c) \
    src/interpreter/statement_executor.c 

MEMORY_SRC = \
    src/memory/environment.c \
    src/memory/memory.c \
    src/memory/object.c \
    src/memory/value.c

LINKER_SRC = src/linker/linker.c

RUNTIME_SRC = src/runtime/registry.c src/runtime/core.c src/runtime/io.c $(wildcard src/runtime/prototype/*.c) 

ERROR_SRC = src/utils/error.c

FULL_PARSER_SRC = $(PARSER_SRC) $(LEXER_SRC)

MAIN_SRC = src/main.c

# Test files
LEXER_TEST = test/lexer/test.c
PARSER_TEST = test/parser/test.c
INTERPRETER_TEST = test/interpreter/test.c

# Output binaries
LEXER_OUT = test/lexer/lexer_test
PARSER_OUT = test/parser/parser_test
INTERPRETER_OUT = test/interpreter/interpreter_test
MAIN_OUT = rufyc

# Default target
all: $(LEXER_OUT) $(PARSER_OUT) $(INTERPRETER_OUT) $(MAIN_OUT)

# --- LEXER BUILD AND RUN ---
$(LEXER_OUT): $(LEXER_SRC) $(LEXER_TEST)
	$(CC) $(CFLAGS) $(DEBUGFLAGS) -o $(LEXER_OUT) $(LEXER_SRC) $(LEXER_TEST) $(UTILS_SRC) $(LDFLAGS)

run-lexer: $(LEXER_OUT)
	./$(LEXER_OUT)

# --- PARSER BUILD AND RUN ---
$(PARSER_OUT): $(LEXER_SRC) $(PARSER_SRC) $(PARSER_TEST)
	$(CC) $(CFLAGS) $(DEBUGFLAGS) -o $(PARSER_OUT) $(LEXER_SRC) $(PARSER_SRC) $(ERROR_SRC) $(PARSER_TEST) $(UTILS_SRC) $(LDFLAGS)

run-parser: $(PARSER_OUT)
	./$(PARSER_OUT)

# --- INTERPRETER TEST ---

$(INTERPRETER_OUT): $(INTERPRETER_TEST) $(INTERPRETER_SRC) $(MEMORY_SRC) $(LINKER_SRC) $(FULL_PARSER_SRC)
	$(CC) $(CFLAGS) $(DEBUGFLAGS) -o $(INTERPRETER_OUT) \
		$(INTERPRETER_TEST) $(INTERPRETER_SRC) $(MEMORY_SRC) $(RUNTIME_SRC) $(LINKER_SRC) $(FULL_PARSER_SRC) $(ERROR_SRC) $(UTILS_SRC) \
		$(LDFLAGS)

run-interpreter: $(INTERPRETER_OUT)
	./$(INTERPRETER_OUT)

run-main: $(MAIN_OUT)
	./$(MAIN_OUT)

$(MAIN_OUT): $(MAIN_SRC) $(INTERPRETER_SRC) $(MEMORY_SRC) $(LINKER_SRC) $(FULL_PARSER_SRC) $(RUNTIME_SRC)
	$(CC) $(CFLAGS) -o $(MAIN_OUT) \
		$(MAIN_SRC) $(INTERPRETER_SRC) $(MEMORY_SRC) $(RUNTIME_SRC) $(LINKER_SRC) $(FULL_PARSER_SRC) $(ERROR_SRC) $(UTILS_SRC) \
		$(LDFLAGS)

# --- CLEAN ---
clean:
	rm -f $(LEXER_OUT) $(PARSER_OUT) $(INTERPRETER_OUT) $(MAIN_OUT)

.PHONY: all run-lexer run-parser clean
