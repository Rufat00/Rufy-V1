#ifndef TOKEN_TYPE_H
#define TOKEN_TYPE_H

typedef enum
{
    /* Special */
    TOKEN_EOF,
    TOKEN_ERROR,

    /* Identifiers & literals */
    TOKEN_IDENTIFIER,
    TOKEN_STRING,
    TOKEN_NUMBER,
    TOKEN_TRUE,
    TOKEN_FALSE,
    TOKEN_NULL,
    TOKEN_NONE,

    /* Keywords */
    TOKEN_FN,
    TOKEN_LET,
    TOKEN_CONST,
    TOKEN_CLASS,
    TOKEN_EXTENDS,
    TOKEN_SELF,
    TOKEN_RETURN,
    TOKEN_YIELD,
    TOKEN_IF,
    TOKEN_ELSE,
    TOKEN_WHILE,
    TOKEN_FOR,
    TOKEN_IN,
    TOKEN_SWITCH,
    TOKEN_MATCH,
    TOKEN_CASE,
    TOKEN_DEFAULT,
    TOKEN_CONTINUE,
    TOKEN_BREAK,
    TOKEN_IMPORT,
    TOKEN_FROM,
    TOKEN_AS,
    TOKEN_EXPORT,
    TOKEN_ENUM,
    TOKEN_PUBLIC,
    TOKEN_STATIC,

    /* Comparison operators */
    TOKEN_EQUAL,         /* == */
    TOKEN_NOT_EQUAL,     /* != */
    TOKEN_GREATER,       /* >  */
    TOKEN_GREATER_EQUAL, /* >= */
    TOKEN_LESS,          /* <  */
    TOKEN_LESS_EQUAL,    /* <= */

    /* Assignment operators */
    TOKEN_ASSIGN,      /* =  */
    TOKEN_EQUAL_PLUS,  /* += */
    TOKEN_EQUAL_MINUS, /* -= */
    TOKEN_EQUAL_STAR,  /* *= */
    TOKEN_EQUAL_SLASH, /* /= */

    /* Arithmetic operators */
    TOKEN_PLUS,      /* +  */
    TOKEN_MINUS,     /* -  */
    TOKEN_STAR,      /* *  */
    TOKEN_SLASH,     /* /  */
    TOKEN_PERCENT,   /* %  */
    TOKEN_STAR_STAR, /* ** */

    /* Logical operators */
    TOKEN_NOT, /* !  */
    TOKEN_AND, /* && */
    TOKEN_OR,  /* || */

    /* Bitwise operators */
    TOKEN_BIT_AND,     /* &  */
    TOKEN_BIT_OR,      /* |  */
    TOKEN_BIT_XOR,     /* ^  */
    TOKEN_BIT_NOT,     /* ~  */
    TOKEN_SHIFT_LEFT,  /* << */
    TOKEN_SHIFT_RIGHT, /* >> */

    /* Other operators */
    TOKEN_DOT,              /* .   */
    TOKEN_COMMA,            /* ,   */
    TOKEN_COLON,            /* :   */
    TOKEN_SEMICOLON,        /* ;   */
    TOKEN_QUESTION,         /* ?   */
    TOKEN_NULLISH_COALESCE, /* ??  */
    TOKEN_ARROW,            /* =>  */
    TOKEN_ELLIPSIS,         /* ... */

    /* Delimiters */
    TOKEN_LEFT_PAREN,   /* ( */
    TOKEN_RIGHT_PAREN,  /* ) */
    TOKEN_LEFT_BRACE,   /* { */
    TOKEN_RIGHT_BRACE,  /* } */
    TOKEN_LEFT_BRACKET, /* [ */
    TOKEN_RIGHT_BRACKET /* ] */
} TokenType;

#endif /* TOKEN_TYPE_H */