#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ------------------------------------------------------------------
   1) Common constants and enumerations
   ------------------------------------------------------------------ */

#define MAX_ID_LEN      128
#define MAX_NUM_CONST   128
#define MAX_SYM_TABLE   1024
#define MAX_PCODE       4096
#define STACK_SIZE      4096

/* The fundamental token codes (minimal set, expanded for Pascal). */
typedef enum {
    /*  0 */ T_PROGRAM,
    /*  1 */ T_LABEL,
    /*  2 */ T_CONST,
    /*  3 */ T_TYPE,
    /*  4 */ T_VAR,
    /*  5 */ T_PROCEDURE,
    /*  6 */ T_FUNCTION,
    /*  7 */ T_BEGIN,
    /*  8 */ T_END,
    /*  9 */ T_IF,
    /* 10 */ T_THEN,
    /* 11 */ T_ELSE,
    /* 12 */ T_WHILE,
    /* 13 */ T_DO,
    /* 14 */ T_REPEAT,
    /* 15 */ T_UNTIL,
    /* 16 */ T_FOR,
    /* 17 */ T_TO,
    /* 18 */ T_DOWNTO,
    /* 19 */ T_OF,
    /* 20 */ T_ARRAY,
    /* 21 */ T_RECORD,
    /* 22 */ T_CASE,
    /* 23 */ T_GOTO,
    /* 24 */ T_FORWARD,
    /* 25 */ T_AND,
    /* 26 */ T_OR,
    /* 27 */ T_NOT,
    /* 28 */ T_DIV,
    /* 29 */ T_MOD,
    /* 30 */ T_IN,
    /* 31 */ T_FILE,
    /* 32 */ T_SET,
    /* 33 */ T_PACKED,
    /* 34 */ T_INTEGER,
    /* 35 */ T_REAL,
    /* 36 */ T_BOOLEAN,
    /* 37 */ T_CHAR,
    /* 38 */ T_WRITE,
    /* 39 */ T_WRITELN,
    /* punctuation or operators */
    T_SEMI,      /* ; */
    T_COLON,     /* : */
    T_COMMA,     /* , */
    T_DOT,       /* . */
    T_DOTDOT,    /* .. */
    T_ASSIGN,    /* := */
    T_EQ,        /* = */
    T_LT,        /* < */
    T_GT,        /* > */
    T_LE,        /* <= */
    T_GE,        /* >= */
    T_NE,        /* <> */
    T_PLUS,      /* + */
    T_MINUS,     /* - */
    T_STAR,      /* * */
    T_SLASH,     /* / */
    T_LPAREN,    /* ( */
    T_RPAREN,    /* ) */
    T_LBRACK,    /* [ */
    T_RBRACK,    /* ] */

    /* literal tokens */
    T_INT_LITERAL,
    T_REAL_LITERAL,
    T_BOOL_LITERAL,
    T_STRING_LITERAL,

    /* identifiers, EOF, unknown */
    T_IDENT,
    T_EOF,
    T_UNKNOWN
} TokenType;

static inline void debugPrintTokenType(void) {
    printf("T_PROGRAM = %d\n", T_PROGRAM);
    printf("T_WRITE = %d\n", T_WRITE);
    printf("T_WRITELN = %d\n", T_WRITELN);
    printf("T_ELSE = %d\n", T_ELSE);  // etc. which might be 8 in your case
    // ...
}

/* Some error codes. Expand as needed. */
typedef enum {
    E_SYNTAX,
    E_UNDECLARED,
    E_DUPLICATE,
    E_TYPE_ERROR,
    E_INTERNAL,
    E_NO_ERROR
} ErrorCode;

/* ------------------------------------------------------------------
   2) Utility macros
   ------------------------------------------------------------------ */
#define fatal(msg)  do { \
  fprintf(stderr, "FATAL ERROR: %s\n", msg); \
  exit(EXIT_FAILURE); \
} while (0)

#endif /* COMMON_H */
