#ifndef AST_H
#define AST_H

#include <stdbool.h>
#include "lexer/token.h"

/* Forward declaration for recursive structure */
typedef struct ASTNode ASTNode;

/*
 * AST node kinds
 */
typedef enum
{
    ASTProgram,
    /* Expressions */
    AST_NODE_LITERAL,
    AST_NODE_IDENTIFIER,
    AST_NODE_BINARY_EXPR,
    AST_NODE_UNARY_EXPR,
    AST_NODE_ASSIGNMENT_EXPR,
    AST_NODE_LOGICAL_EXPR,
    AST_NODE_CALL_EXPR,
    AST_NODE_MEMBER_EXPR,
    AST_NODE_SELF_EXPR,
    AST_NODE_SUPER_EXPR,
    AST_NODE_ARRAY_EXPR,
    AST_NODE_OBJECT_EXPR,
    AST_NODE_FUNCTION_EXPR,

    /* Statements */
    AST_NODE_EXPRESSION_STATEMENT,
    AST_NODE_BLOCK_STATEMENT,
    AST_NODE_IF_STATEMENT,
    AST_NODE_WHILE_STATEMENT,
    AST_NODE_FOR_STATEMENT,
    AST_NODE_RETURN_STATEMENT,
    AST_NODE_YIELD_STATEMENT,
    AST_NODE_BREAK_STATEMENT,
    AST_NODE_CONTINUE_STATEMENT,
    AST_NODE_SWITCH_STATEMENT,
    AST_NODE_MATCH_STATEMENT,
    AST_NODE_CASE_CLAUSE,

    /* Declarations */
    AST_NODE_VARIABLE_DECLARATION,
    AST_NODE_FUNCTION_DECLARATION,
    AST_NODE_CLASS_DECLARATION,
    AST_NODE_ENUM_DECLARATION,
    AST_NODE_METHOD_DECLARATION,
    AST_NODE_PROPERTY_DECLARATION,

    /* Modules */
    AST_NODE_IMPORT_DECLARATION,
    AST_NODE_EXPORT_DECLARATION
} ASTNodeType;

/* Operators used by expressions */
typedef enum
{
    OPERATOR_ADD,
    OPERATOR_SUB,
    OPERATOR_MUL,
    OPERATOR_DIV,
    OPERATOR_MOD,
    OPERATOR_POW,
    OPERATOR_EQUAL,
    OPERATOR_NOT_EQUAL,
    OPERATOR_LESS,
    OPERATOR_LESS_EQUAL,
    OPERATOR_GREATER,
    OPERATOR_GREATER_EQUAL,
    OPERATOR_AND,
    OPERATOR_OR,
    OPERATOR_ASSIGN,
    OPERATOR_PLUS_ASSIGN,
    OPERATOR_MINUS_ASSIGN,
    OPERATOR_MUL_ASSIGN,
    OPERATOR_DIV_ASSIGN,
    OPERATOR_NOT,
    OPERATOR_NEGATE,
    OPERATOR_BIT_AND,
    OPERATOR_BIT_OR,
    OPERATOR_BIT_XOR,
    OPERATOR_SHIFT_LEFT,
    OPERATOR_SHIFT_RIGHT,
    OPERATOR_NULLISH_COALESCE
} OperatorType;

typedef struct
{
    bool is_public;
    bool is_static;
    bool is_field;
    char *name;
    ASTNode *initializer; // For fields with `=`
    char **parameters;    // For methods
    int param_count;
    ASTNode *body; // For methods
} ClassMember;

/*
 * AST node payload
 */
struct ASTNode
{
    ASTNodeType type;
    Token original_token;

    union
    {
        struct
        {
            ASTNode **statements;
            int count;
        } program;

        /* Literal */
        struct
        {
            enum
            {
                LITERAL_STRING,
                LITERAL_NUMBER,
                LITERAL_BOOL,
                LITERAL_NULL,
                LITERAL_NONE
            } kind;
            union
            {
                char *string_value;
                double number_value;
                bool bool_value;
            };
        } literal;

        /* Identifier */
        struct
        {
            char *name;
        } identifier;

        /* Binary expression */
        struct
        {
            OperatorType operator_type;
            ASTNode *left;
            ASTNode *right;
        } binary_expr;

        /* Unary expression */
        struct
        {
            OperatorType operator_type;
            ASTNode *operand;
        } unary_expr;

        /* Assignment */
        struct
        {
            ASTNode *target;
            OperatorType operator_type;
            ASTNode *value;
        } assignment_expr;

        /* Logical */
        struct
        {
            OperatorType operator_type;
            ASTNode *left;
            ASTNode *right;
        } logical_expr;

        /* Call */
        struct
        {
            ASTNode *callee;
            ASTNode **arguments;
            int argument_count;
        } call_expr;

        /* Member: obj.prop or obj[expr] */
        struct
        {
            ASTNode *object;
            ASTNode *property;
            bool computed;
        } member_expr;

        /* Expression statement */
        struct
        {
            ASTNode *expression;
        } expression_statement;

        /* Block */
        struct
        {
            ASTNode **statements;
            int statement_count;
        } block;

        /* If */
        struct
        {
            ASTNode *condition;
            ASTNode *then_branch;
            ASTNode *else_branch;
        } if_statement;

        /* While */
        struct
        {
            ASTNode *condition;
            ASTNode *body;
        } while_statement;

        /* For */
        struct
        {
            char *iterator_name; // variable name (e.g., "x")
            ASTNode *iterable;   // expression producing iterable
            ASTNode *body;       // loop body
        } for_statement;

        /* Return */
        struct
        {
            ASTNode *expression;
        } return_statement;

        /* Yield */

        struct
        {
            ASTNode *expression;
        } yield_statement;

        /* Switch */
        struct
        {
            ASTNode *expression;
            ASTNode **cases;
            int case_count;
            ASTNode *default_case;
        } switch_statement;
        struct
        {
            ASTNode *match_expression;
            ASTNode *body;
        } case_clause;

        /* Variable */
        struct
        {
            char *name;
            bool is_constant;
            ASTNode *initializer;
        } variable_declaration;

        /* Function */
        struct
        {
            char *name;         // function name (NULL if anonymous)
            char **parameters;  // parameter names
            ASTNode **defaults; // default expressions (NULL if no default)
            int param_count;
            ASTNode *body;     // block statement
            bool is_generator; // true if function contains yield
        } function_declaration;

        /* Class */
        struct
        {
            char *name;
            char *superclass_name; // nullable
            ClassMember *members;
            int member_count;
        } class_declaration;

        struct
        {
            char *name; /* Enum name, e.g. "Shape"              */
            int variant_count;
            struct
            {
                char *name;         // Variant name
                char **field_names; // Optional named fields (NULL for tuple/unit variants)
                int field_count;
            } *variants;
        } enum_declaration;

        /* Object / Array literals */
        struct
        {
            char **keys;
            ASTNode **values;
            int length;
        } object_expr;

        struct
        {
            ASTNode **elements;
            int length;
        } array_expr;

        // Import Declaration
        struct
        {
            char **names;
            char **aliases;
            int name_count;
            char *default_name;
            char *module_path;
            bool is_side_effect_only;
        } import_declaration;

        /* Export */
        struct
        {
            ASTNode *value;
        } export_declaration;
    };
};

#endif /* AST_H */