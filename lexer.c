#include "lexer.h"

FILE *g_input = NULL;
int   g_line  = 1;    /* track line number for error messages */

/* utility: check if c is a valid start of an identifier */
static int isAlpha_(int c) {
    return isalpha(c) || (c == '_');
}
static int isAlnum_(int c) {
    return isalnum(c) || (c == '_');
}

/*
   A small table of keywords. In a full compiler, you'd handle more
   systematically or with a perfect-hash, etc.
*/
typedef struct {
    const char *kw;
    TokenType   t;
} KeyWord;

static KeyWord keywords[] = {
    {"program",   T_PROGRAM},
    {"label",     T_LABEL},
    {"const",     T_CONST},
    {"type",      T_TYPE},
    {"var",       T_VAR},
    {"procedure", T_PROCEDURE},
    {"function",  T_FUNCTION},
    {"begin",     T_BEGIN},
    {"end",       T_END},
    {"if",        T_IF},
    {"then",      T_THEN},
    {"else",      T_ELSE},
    {"while",     T_WHILE},
    {"do",        T_DO},
    {"repeat",    T_REPEAT},
    {"until",     T_UNTIL},
    {"for",       T_FOR},
    {"to",        T_TO},
    {"downto",    T_DOWNTO},
    {"of",        T_OF},
    {"array",     T_ARRAY},
    {"record",    T_RECORD},
    {"case",      T_CASE},
    {"goto",      T_GOTO},
    {"forward",   T_FORWARD},
    {"and",       T_AND},
    {"or",        T_OR},
    {"not",       T_NOT},
    {"div",       T_DIV},
    {"mod",       T_MOD},
    {"in",        T_IN},
    {"file",      T_FILE},
    {"set",       T_SET},
    {"packed",    T_PACKED},
    {"integer",   T_INTEGER},
    {"real",      T_REAL},
    {"boolean",   T_BOOLEAN},
    {"char",      T_CHAR},
    {"write",     T_WRITE},     /* T_WRITE == 38, if that’s your order */
    {"writeln",   T_WRITELN},  /* T_WRITELN == 39 */
    {NULL,        T_UNKNOWN}
};



void initLexer(const char *filename) {
    g_input = fopen(filename, "r");
    if (!g_input) {
        fprintf(stderr, "Cannot open file '%s'\n", filename);
        exit(EXIT_FAILURE);
    }
    g_line = 1;
}

void closeLexer(void) {
    if (g_input) fclose(g_input);
    g_input = NULL;
}

/* Skip whitespace and handle comments. */
static void skipWhitespaceAndComments(void) {
    int c;
    while ((c = fgetc(g_input)) != EOF) {
        if (c == ' ' || c == '\t' || c == '\r') {
            continue; /* skip */
        } else if (c == '\n') {
            g_line++;
        }
        else if (c == '{') {
            /* consume comment until '}' or EOF */
            int c2;
            while ((c2 = fgetc(g_input)) != EOF && c2 != '}') {
                if (c2 == '\n') g_line++;
            }
            /* if c2 == EOF => unclosed comment => ignore or error */
        }
        else {
            /* not whitespace or comment start, so push back */
            ungetc(c, g_input);
            return;
        }
    }
}

/* Return a token of type t with the given text */
static Token makeToken(TokenType t, const char *txt) {
    Token token;
    token.type = t;
    strncpy(token.text, txt, MAX_ID_LEN);
    token.text[MAX_ID_LEN] = '\0';
    token.val.ival = 0;  /* default */
    return token;
}

/* Attempt to match an identifier or keyword. c is first char read. */
static Token lexIdentifierOrKeyword(int c) {
    char buffer[MAX_ID_LEN+1];
    int idx = 0;
    buffer[idx++] = (char)c;

    /* read rest of ident */
    while (1) {
        int c2 = fgetc(g_input);
        if (isAlnum_(c2)) {
            if (idx < MAX_ID_LEN) {
                buffer[idx++] = (char)c2;
            }
            else {
                /* overflow in ident length, keep reading, but ignore. */
            }
        } else {
            ungetc(c2, g_input);
            break;
        }
    }
    buffer[idx] = '\0';

    /* Check if it matches a keyword */
    for (int i = 0; keywords[i].kw != NULL; i++) {
        if (strcasecmp(buffer, keywords[i].kw) == 0) {
            return makeToken(keywords[i].t, buffer);
        }
    }
    /* otherwise, it's an identifier */
    Token token = makeToken(T_IDENT, buffer);
    return token;
}

/* Attempt to lex a number (int or real). c is first digit. */
static Token lexNumber(int c) {
    // c est le premier digit
    char buffer[256];
    int idx = 0;
    buffer[idx++] = (char)c;
    int hasDot = 0;

    while (1) {
        int c2 = fgetc(g_input);
        if (isdigit(c2)) {
            // accumuler
            if (idx < 255) buffer[idx++] = (char)c2;
        } else if (c2 == '.') {
            // Vérifier si le prochain est aussi un '.'
            int c3 = fgetc(g_input);
            if (c3 == '.') {
                // On a détecté ".." => on remet c3 dans le flux
                // + c2 pour que la suite voie "DOTDOT"
                ungetc(c3, g_input);
                ungetc(c2, g_input);
                break; // on sort => le nombre s’arrête avant le "."
            } else {
                // c3 != '.' => c'est vraiment un point décimal
                ungetc(c3, g_input);
                if (!hasDot) {
                    hasDot = 1;
                    if (idx < 255) buffer[idx++] = '.';
                } else {
                    // deuxième point => number mal formé ou double ?
                    // ...
                }
            }
        } else {
            // pas un chiffre ni '.', on arrête
            ungetc(c2, g_input);
            break;
        }
    }
    buffer[idx] = '\0';

    // si hasDot => T_REAL_LITERAL, sinon T_INT_LITERAL
    Token token;
    if (hasDot) {
        token = makeToken(T_REAL_LITERAL, buffer);
        token.val.rval = atof(buffer);
    } else {
        token = makeToken(T_INT_LITERAL, buffer);
        token.val.ival = atol(buffer);
    }
    return token;
}


/* Attempt to lex a string literal (Pascal uses single quote 'string'). */
static Token lexStringLiteral(void) {
    char buffer[256];
    int idx = 0;
    while (1) {
        int c = fgetc(g_input);
        if (c == EOF || c == '\n') {
            /* string not closed. We can handle error or partial. */
            break;
        }
        if (c == '\'') {
            /* if next char is also a single quote, that's an escaped apostrophe inside the string.
               In standard Pascal, doubled single quotes within strings are used to represent one single quote. */
            int c2 = fgetc(g_input);
            if (c2 == '\'') {
                if (idx < 255) buffer[idx++] = '\'';
                continue;
            } else {
                /* string closed. push back c2 if not EOF. */
                if (c2 != EOF) ungetc(c2, g_input);
                break;
            }
        }
        else {
            if (idx < 255) {
                buffer[idx++] = (char)c;
            }
        }
    }
    buffer[idx] = '\0';
    Token tk = makeToken(T_STRING_LITERAL, buffer);
    return tk;
}

/*
   getNextToken: main entry point.
   We skip whitespace and comments, then attempt to lex a token.
*/
Token getNextToken(void) {
    skipWhitespaceAndComments();
    int c = fgetc(g_input);
    if (c == EOF) {
        return makeToken(T_EOF, "EOF");
    }

    /* check single-char tokens / punctuation */
    switch (c) {
    case '+': return makeToken(T_PLUS, "+");
    case '-': return makeToken(T_MINUS, "-");
    case '*': return makeToken(T_STAR, "*");
    case '/': return makeToken(T_SLASH, "/");
    case '=': return makeToken(T_EQ, "=");
    case '<':
    {
        int c2 = fgetc(g_input);
        if (c2 == '=') {
            return makeToken(T_LE, "<=");
        } else if (c2 == '>') {
            return makeToken(T_NE, "<>");
        } else {
            ungetc(c2, g_input);
            return makeToken(T_LT, "<");
        }
    }
    case '>':
    {
        int c2 = fgetc(g_input);
        if (c2 == '=') {
            return makeToken(T_GE, ">=");
        } else {
            ungetc(c2, g_input);
            return makeToken(T_GT, ">");
        }
    }
    case ':':
    {
        int c2 = fgetc(g_input);
        if (c2 == '=') {
            return makeToken(T_ASSIGN, ":=");
        } else {
            ungetc(c2, g_input);
            return makeToken(T_COLON, ":");
        }
    }
    case ';': return makeToken(T_SEMI, ";");
    case ',': return makeToken(T_COMMA, ",");
    case '.':
    {
        int c2 = fgetc(g_input);
        if (c2 == '.') {
            return makeToken(T_DOTDOT, "..");
        } else {
            ungetc(c2, g_input);
            return makeToken(T_DOT, ".");
        }
    }
    case '(':
        return makeToken(T_LPAREN, "(");
    case ')':
        return makeToken(T_RPAREN, ")");
    case '[':
        return makeToken(T_LBRACK, "[");
    case ']':
        return makeToken(T_RBRACK, "]");
    case '\'':
        /* string literal or character literal */
        return lexStringLiteral();
    default:
        break;
    }

    /* check if c is alpha => ident or keyword */
    if (isAlpha_(c)) {
        return lexIdentifierOrKeyword(c);
    }
    /* check if digit => number */
    if (isdigit(c)) {
        return lexNumber(c);
    }

    /* fallback unknown */
    char buf[2];
    buf[0] = (char)c;
    buf[1] = '\0';
    return makeToken(T_UNKNOWN, buf);
}

/* We can implement peek by storing the last token globally or using
   ungetc. For simplicity, here is a naive approach using a static. */
static int  hasPeeked = 0;
static Token peekedToken;

Token peekNextToken(void) {
    if (!hasPeeked) {
        peekedToken = getNextToken();
        hasPeeked = 1;
    }
    return peekedToken;
}

void lexerError(const char *msg) {
    fprintf(stderr, "Lexer error on line %d: %s\n", g_line, msg);
    exit(EXIT_FAILURE);
}

/* Utility so the parser can "consume" the peeked token. */
Token _internal_consumePeek(void) {
    if (hasPeeked) {
        hasPeeked = 0;
        return peekedToken;
    }
    return getNextToken();
}

