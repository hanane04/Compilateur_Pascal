#ifndef LEXER_H
#define LEXER_H

#include "common.h"

extern FILE *g_input;  /* the input file stream */
extern int   g_line;   /* current line number, for error reporting */

typedef struct {
    TokenType type;  /* which token kind */
    char      text[MAX_ID_LEN + 1]; /* store literal or identifier name */
    union {
        long   ival;
        double rval;
    } val;
} Token;

/* Initialize the lexer, set g_input, etc. */
void initLexer(const char *filename);

/* Close the lexer input. */
void closeLexer(void);

/* Get next token from input. */
Token getNextToken(void);

/* Peek the next token without consuming it. */
Token peekNextToken(void);

/* Error handling for the lexer. */
void lexerError(const char *msg);

Token _internal_consumePeek(void);

#endif /* LEXER_H */
