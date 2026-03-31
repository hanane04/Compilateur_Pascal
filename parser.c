#include "common.h"
#include "parser.h"
#include "lexer.h"
#include "symtable.h"
#include "codegen.h"

/* On utilise la technique du "current token" global pour le parser. */
static Token currentToken;

/* prototypes internes */
static void advance(void);
static void eat(TokenType t);
static void parseBlock(void);
static void parseConstDeclarations(void);
static void parseTypeDeclarations(void);
static void parseTypeDenoter(const char *typeName);
static void parseArrayType(const char *typeName);
static void parseRecordType(const char *typeName);
static void parseVarDeclarations(void);
static void parseStatement(void);
static void parseCompoundStatement(void);
static void parseExpression(void);
static void parseTerm(void);
static void parseFactor(void);
static void parseSimpleStatement(void);
static void parseIfStatement(void);
static void parseWhileStatement(void);
static void parseForStatement(void);
static void parseRepeatStatement(void);
static void parseCaseStatement(void);
static void parseWriteStatement(void);
static void parseArithmeticExpression(void);

/* ------------------------------------------------------------------
   1) Avancement du lexer
   ------------------------------------------------------------------ */
static void advance(void) {
    currentToken = _internal_consumePeek(); /* get next or consume peeked token */
    fprintf(stderr, "[DEBUG] advance() called, new currentToken = %d (%s)\n", currentToken.type, currentToken.text);
}

static void eat(TokenType t) {
    if (currentToken.type == t) {
        advance();
    } else {
        fprintf(stderr, "Parse error: expected token %d got token %d (%s)\n",
                t, currentToken.type, currentToken.text);
        exit(EXIT_FAILURE);
    }
}

/* ------------------------------------------------------------------
   2) parseProgram (point d'entrée)
   <program> ::= "program" <identifier> ";" <block> "."
   ------------------------------------------------------------------ */
void parseProgram(void) {
    fprintf(stderr, "[DEBUG parseProgram] T_PROGRAM is %d\n", T_PROGRAM);
    advance(); /* get the first token */

    eat(T_PROGRAM);
    if (currentToken.type != T_IDENT) {
        fprintf(stderr, "Error: program identifier expected\n");
        exit(EXIT_FAILURE);
    }
    /* We can store program name if we want. */
    char progName[MAX_ID_LEN+1];
    strncpy(progName, currentToken.text, MAX_ID_LEN);
    progName[MAX_ID_LEN] = '\0';

    advance();
    eat(T_SEMI);

    parseBlock();

    /* The final '.' */
    eat(T_DOT);

    /* after finishing block, generate a HLT instruction */
    genCode0(PC_HLT);
}

/* ------------------------------------------------------------------
   3) parseBlock
   <block> ::= [ <const> ] [ <type> ] [ <var> ] <compound-statement>
   ------------------------------------------------------------------ */
static void parseBlock(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseBlock, currentToken = %d (%s)\n",
    currentToken.type, currentToken.text);
    if (currentToken.type == T_CONST) {
        parseConstDeclarations();
    }
    if (currentToken.type == T_TYPE) {
        parseTypeDeclarations();
    }
    if (currentToken.type == T_VAR) {
        parseVarDeclarations();
    }

    /* skip procedure/function part in skeleton, or handle if you'd like */

    /* parse statement-part => <compound-statement> */
    parseCompoundStatement();
}

/* ------------------------------------------------------------------
   4) parseConstDeclarations
   "const" <identifier> "=" <constant> ";" { ... }
   ------------------------------------------------------------------ */
static void parseConstDeclarations(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseConst, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    eat(T_CONST);
    while (currentToken.type == T_IDENT) {
        char name[MAX_ID_LEN+1];
        strncpy(name, currentToken.text, MAX_ID_LEN);
        name[MAX_ID_LEN] = '\0';
        advance();

        eat(T_EQ);

        if (currentToken.type == T_INT_LITERAL) {
            int idx = insertSymbol(name, SYM_CONST, TYPE_INT, NULL);
            if (idx >= 0) {
                g_symTable[idx].ival = currentToken.val.ival;
            }
            advance();
        }
        else if (currentToken.type == T_REAL_LITERAL) {
             int idx = insertSymbol(name, SYM_CONST, TYPE_REAL, NULL);
              if (idx >= 0) {
                 g_symTable[idx].rval = currentToken.val.rval;
              }
              advance();
        }
        else {
            fprintf(stderr, "Only integer and real const supported in this skeleton\n");
            exit(EXIT_FAILURE);
        }

        eat(T_SEMI);
    }
}

/* ------------------------------------------------------------------
   5) parseTypeDeclarations
   "type" <ident> "=" <type-denoter> ";" { ... }
   ------------------------------------------------------------------ */
static void parseTypeDeclarations(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseType, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    eat(T_TYPE);
    while (currentToken.type == T_IDENT) {
        char typeName[MAX_ID_LEN+1];
        strncpy(typeName, currentToken.text, MAX_ID_LEN);
        typeName[MAX_ID_LEN] = '\0';
        advance(); // consume the ident

        eat(T_EQ);

        parseTypeDenoter(typeName);

        eat(T_SEMI);
    }
}

/* ------------------------------------------------------------------
   parseTypeDenoter
   reconnait integer, real, array[...] of..., record...end, etc.
   ------------------------------------------------------------------ */
static void parseTypeDenoter(const char *typeName) {
    fprintf(stderr, "[DEBUG] Entre dans parseDenoter, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    switch (currentToken.type) {
    case T_INTEGER:
        insertSymbol(typeName, SYM_TYPE, TYPE_INT, NULL);
        advance(); // consomme 'integer'
        break;

    case T_REAL:
        insertSymbol(typeName, SYM_TYPE, TYPE_REAL, NULL);
        advance(); // consomme 'real'
        break;

    case T_ARRAY:
        parseArrayType(typeName);
        break;

    case T_RECORD:
        parseRecordType(typeName);
        break;

    default:
        fprintf(stderr, "Unsupported type denoter in parseTypeDenoter (token=%d)\n", currentToken.type);
        exit(EXIT_FAILURE);
    }
}

/* ------------------------------------------------------------------
   parseArrayType
   gère: array [ <int>.. <int> ] of (integer | real | <ident>)
   ------------------------------------------------------------------ */
static void parseArrayType(const char *typeName) {
    fprintf(stderr, "[DEBUG] Entre dans parseArrayType, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    eat(T_ARRAY);
    eat(T_LBRACK);

    // borne inf
    if (currentToken.type != T_INT_LITERAL) {
        fprintf(stderr, "Array lower bound must be an integer literal\n");
        exit(EXIT_FAILURE);
    }
    long lowerBound = currentToken.val.ival;
    advance();

    eat(T_DOTDOT);

    // borne sup
    if (currentToken.type != T_INT_LITERAL) {
        fprintf(stderr, "Array upper bound must be an integer literal\n");
        exit(EXIT_FAILURE);
    }
    long upperBound = currentToken.val.ival;
    advance();

    eat(T_RBRACK);
    eat(T_OF);

    /* reconnaitre le type d'élément */
    BaseType elemBase = TYPE_UNDEFINED;
    int elemTypeIndex = -1;
    Symbol *userTypeSym = NULL;

    if (currentToken.type == T_INTEGER) {
        elemBase = TYPE_INT;
        advance();
    } else if (currentToken.type == T_REAL) {
        elemBase = TYPE_REAL;
        advance();
    } else if (currentToken.type == T_IDENT) {
        // c'est un type utilisateur ?
        int symIdx = findSymbol(currentToken.text);
        if (symIdx < 0) {
            fprintf(stderr, "Unknown type '%s'\n", currentToken.text);
            exit(EXIT_FAILURE);
        }
        userTypeSym = &g_symTable[symIdx];
        if (userTypeSym->kind != SYM_TYPE) {
            fprintf(stderr, "Identifier '%s' is not a type\n", currentToken.text);
            exit(EXIT_FAILURE);
        }
        elemBase = userTypeSym->basetype;
        elemTypeIndex = symIdx;
        advance();
    } else {
        fprintf(stderr, "Array element type not supported here\n");
        exit(EXIT_FAILURE);
    }

    /* Créer TypeDescriptor pour l'array */
    TypeDescriptor *desc = malloc(sizeof(TypeDescriptor));
    if (desc == NULL) {
        fprintf(stderr, "Erreur d'allocation de mémoire pour TypeDescriptor\n");
        exit(EXIT_FAILURE);
    }
    memset(desc, 0, sizeof(TypeDescriptor));
    desc->arrayInfo.lowerBound = lowerBound;
    desc->arrayInfo.upperBound = upperBound;
    if (userTypeSym) {
        desc->arrayInfo.elementTypeIndex = elemTypeIndex;
    } else {
        desc->arrayInfo.elementTypeIndex = (int)elemBase;
    }

    /* Insérer le nouveau type dans la table des symboles avec TypeDescriptor */
    int newTypeIdx = insertSymbol(typeName, SYM_TYPE, TYPE_ARRAY, desc);

    fprintf(stderr, "[DEBUG parseArrayType] TypeDescriptor for %s set with elementTypeIndex %d\n", typeName, desc->arrayInfo.elementTypeIndex);
}

/* ------------------------------------------------------------------
   parseRecordType
   gère: record field1: type; field2: type; ... end
   ------------------------------------------------------------------ */
static void parseRecordType(const char *typeName) {
    fprintf(stderr, "[DEBUG] Entre dans parseRecordType, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    eat(T_RECORD);

    // Créer un TypeDescriptor pour le record
    TypeDescriptor *desc = malloc(sizeof(TypeDescriptor));
    if (!desc) {
        fprintf(stderr, "Memory allocation error\n");
        exit(EXIT_FAILURE);
    }
    memset(desc, 0, sizeof(TypeDescriptor));
    RecordInfo *ri = &desc->recordInfo;
    ri->fieldCount = 0;
    ri->recordSize = 0;

    // Tant qu'on voit un ident => c'est un champ
    while (currentToken.type == T_IDENT) {
        char fieldName[MAX_ID_LEN+1];
        strncpy(fieldName, currentToken.text, MAX_ID_LEN);
        fieldName[MAX_ID_LEN] = '\0';
        advance();  // consomme l'ident du champ

        eat(T_COLON);

        BaseType fbase = TYPE_UNDEFINED;
        int fieldSymIndex = -1;  // si c’est un type utilisateur

        // on regarde le token pour le type
        switch (currentToken.type) {

        case T_INTEGER:
            fbase = TYPE_INT;
            advance();
            break;

        case T_REAL:
            fbase = TYPE_REAL;
            advance();
            break;

        case T_BOOLEAN:
            fbase = TYPE_BOOL;
            advance();
            break;

        case T_CHAR:
            fbase = TYPE_CHAR;
            advance();
            break;

        case T_IDENT: {
            // c'est un type défini par l'utilisateur ?
            int sidx = findSymbol(currentToken.text);
            if (sidx < 0) {
                fprintf(stderr, "Unknown type '%s' in record field\n", currentToken.text);
                exit(EXIT_FAILURE);
            }
            Symbol *tsym = &g_symTable[sidx];
            if (tsym->kind != SYM_TYPE) {
                fprintf(stderr, "Identifier '%s' in record field is not a type\n", currentToken.text);
                exit(EXIT_FAILURE);
            }
            fbase = tsym->basetype;        // ex TYPE_ARRAY, TYPE_RECORD, TYPE_INT, etc.
            fieldSymIndex = sidx;          // on mémorise l'index du type
            advance();
            }
            break;

        default:
            fprintf(stderr, "Record field type not supported yet (only int/real/boolean/char or user-defined type)\n");
            exit(EXIT_FAILURE);
        }

        // On stocke les infos dans la structure de record
        int fc = ri->fieldCount;
        strncpy(ri->fields[fc].fieldName, fieldName, MAX_ID_LEN);
        ri->fields[fc].fieldName[MAX_ID_LEN] = '\0';

        // Soit on stocke juste "fbase" si c’est un type primitif,
        // soit on met "ri->fields[fc].typeIndex = fieldSymIndex" si c’est un type user
        if (fieldSymIndex >= 0) {
            // on met le sidx dans typeIndex => ça signifie “complex type”
            ri->fields[fc].typeIndex = fieldSymIndex;
        } else {
            // c’est un BaseType direct => on range (int)fbase
            ri->fields[fc].typeIndex = (int)fbase;
        }

        // Calcul de l’offset => size
        if (fieldSymIndex >= 0) {
            // user-defined => compute la taille
            Symbol *ts = &g_symTable[fieldSymIndex];
            int sz = computeTypeSize(ts->basetype, ts->typeDesc);
            ri->fields[fc].offset = ri->recordSize;
            ri->recordSize += sz;
        } else {
            // un type primitif => +1
            ri->fields[fc].offset = ri->recordSize;
            ri->recordSize += 1;
        }

        ri->fieldCount++;

        eat(T_SEMI);
    }

    eat(T_END);

    /* Insérer le type record dans la table des symboles avec TypeDescriptor */
    int newTypeIdx = insertSymbol(typeName, SYM_TYPE, TYPE_RECORD, desc);

    fprintf(stderr, "[DEBUG parseRecordType] TypeDescriptor for %s set with recordSize %d\n", typeName, desc->recordInfo.recordSize);
}

/* ------------------------------------------------------------------
   6) parseVarDeclarations
   "var" <ident> {, <ident>} : <type> ;  { ... }
   ------------------------------------------------------------------ */
static void parseVarDeclarations(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseVarDeclarations, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    eat(T_VAR);
    while (currentToken.type == T_IDENT) {
        fprintf(stderr, "[DEBUG parseVarDeclarations] Starting new var declaration with identifier %s\n", currentToken.text);
        fprintf(stderr, "[DEBUG parseVarDeclarations] got identifier %s\n", currentToken.text);
        char varlist[64][MAX_ID_LEN+1];
        int varCount = 0;

        // On récupère une liste d'identifiants
        do {
            if (currentToken.type == T_IDENT) {
                fprintf(stderr, "[DEBUG parssseVarDeclarations] got identifier %s\n", currentToken.text);
                strncpy(varlist[varCount], currentToken.text, MAX_ID_LEN);
                varlist[varCount][MAX_ID_LEN] = '\0';
                varCount++;
                advance();
            } else {
                fprintf(stderr, "Identifier expected in var declarations\n");
                exit(EXIT_FAILURE);
            }
            if (currentToken.type == T_COMMA) {
                fprintf(stderr, "[DEBUG parseVarDeclarations] Found comma, continuing to collect identifiers\n");
                advance();
            } else {
                fprintf(stderr, "[DEBUG parseVarDeclarations] No comma found, stopping identifier collection\n");
                break;
            }
        } while (1);

        fprintf(stderr, "[DEBUG parseVarDeclarations] Ate colon after variable list\n");
        eat(T_COLON);
        fprintf(stderr, "[DEBUG parseVarDeclarations] Current token after colon: %d (%s)\n", currentToken.type, currentToken.text);

        BaseType btype = TYPE_UNDEFINED;
        int userTypeIndex = -1;

        if (currentToken.type == T_INTEGER) {
            btype = TYPE_INT;
            fprintf(stderr, "[DEBUG parseVarDeclarations] Detected type: integer\n");
            advance();
        } else if (currentToken.type == T_REAL) {
            btype = TYPE_REAL;
            fprintf(stderr, "[DEBUG parseVarDeclarations] Detected type: real\n");
            advance();
        } else if (currentToken.type == T_BOOLEAN) {
            btype = TYPE_BOOL;
            fprintf(stderr, "[DEBUG parseVarDeclarations] Detected type: boolean\n");
            advance();
        } else if (currentToken.type == T_CHAR) {
            btype = TYPE_CHAR;
            fprintf(stderr, "[DEBUG parseVarDeclarations] Detected type: char\n");
            advance();
        } else if (currentToken.type == T_IDENT) {
            int sidx = findSymbol(currentToken.text);
            if (sidx < 0) {
                fprintf(stderr, "Unknown type %s\n", currentToken.text);
                exit(EXIT_FAILURE);
            }
            Symbol *tsym = &g_symTable[sidx];
            if (tsym->kind != SYM_TYPE) {
                fprintf(stderr, "Not a type: %s\n", currentToken.text);
                exit(EXIT_FAILURE);
            }
            btype = tsym->basetype;  // ex TYPE_ARRAY, TYPE_RECORD, ...
            userTypeIndex = sidx;
            fprintf(stderr, "[DEBUG parseVarDeclarations] Detected user-defined type: %s\n", tsym->name);
            advance();
        } else {
            fprintf(stderr, "varDecl: unsupported type token=%d\n", currentToken.type);
            exit(EXIT_FAILURE);
        }

        fprintf(stderr, "[DEBUG parseVarDeclarations] Ate type token and processed type\n");
        eat(T_SEMI);
        fprintf(stderr, "[DEBUG parseVarDeclarations] After eat(T_SEMI), currentToken = %d (%s)\n", currentToken.type, currentToken.text);

        // Créer les symboles pour chacune des variables
        for (int i = 0; i < varCount; i++) {
            TypeDescriptor *typeDesc = NULL;
            if (userTypeIndex >= 0) {
                typeDesc = g_symTable[userTypeIndex].typeDesc;
            }
            int idx = insertSymbol(varlist[i], SYM_VAR, btype, typeDesc);
            // Pas besoin de réassigner typeDesc ici car il est passé lors de l'insertion
            fprintf(stderr, "[DEBUG parseVarDeclarations] Variable %s inserted into symTable with typeDesc=%p\n", varlist[i], (void*)typeDesc);
        }
    }
    fprintf(stderr, "[DEBUG] Sort de parseVarDeclarations\n");
}


/* ------------------------------------------------------------------
   7) parseCompoundStatement
   "begin" <statement> { ";" <statement> } "end"
   ------------------------------------------------------------------ */
static void parseCompoundStatement(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseCompound, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    eat(T_BEGIN);
    parseStatement();
    while (currentToken.type == T_SEMI) {
        eat(T_SEMI);
        parseStatement();
    }
    eat(T_END);
}

/* parseWriteStatement => traite write(...) ou writeln(...) */
static void parseWriteStatement(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseWrite, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    int isWriteln = (currentToken.type == T_WRITELN);
    advance(); /* consume WRITE or WRITELN */
    eat(T_LPAREN);

    if (currentToken.type != T_RPAREN) {
        do {
            if (currentToken.type == T_STRING_LITERAL) {
                genCodeS(PC_PRS, currentToken.text);
                advance();
            } else {
                parseExpression();
                genCode0(PC_PRN);
            }
            if (currentToken.type == T_COMMA) {
                advance();
            } else {
                break;
            }
        } while (1);
    }

    eat(T_RPAREN);
    if (isWriteln) {
        genCode0(PC_WRLN);
    }
}

/* parseStatement => dirige vers la bonne forme de statement (if, while, etc.) */
static void parseStatement(void) {
    fprintf(stderr, "[DEBUG] Entre dans parse, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    if (currentToken.type == T_WRITE || currentToken.type == T_WRITELN) {
        parseWriteStatement();
        return;
    }
    switch (currentToken.type) {
    case T_IDENT:
        parseSimpleStatement();
        break;
    case T_IF:
        parseIfStatement();
        break;
    case T_WHILE:
        parseWhileStatement();
        break;
    case T_FOR:
        parseForStatement();
        break;
    case T_REPEAT:
        parseRepeatStatement();
        break;
    case T_CASE:
        parseCaseStatement();
        break;
    case T_BEGIN:
        parseCompoundStatement();
        break;
    default:
        /* empty statement */
        break;
    }
}

/* parseSimpleStatement => assignment, etc. */
static void parseSimpleStatement(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseSimple, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    // 0) Gérer write/writeln ?
    if (currentToken.type == T_WRITE || currentToken.type == T_WRITELN) {
        parseWriteStatement();
        return;
    }

    // 1) On s’attend à un ident
    if (currentToken.type != T_IDENT) {
        fprintf(stderr, "SimpleStatement error: identifier expected\n");
        exit(EXIT_FAILURE);
    }
    int idx = findSymbol(currentToken.text);
    if (idx < 0) {
        fprintf(stderr, "Undeclared identifier: %s\n", currentToken.text);
        exit(EXIT_FAILURE);
    }
    Symbol *sym = &g_symTable[idx];
    advance(); // consomme l’ident

    // 2) Charger l'adresse de base (var globale) => LDA idx
    genCode1(PC_LDA, sym->address);

    // 3) Si c’est un tableau => on gère [index] si besoin
    if (sym->basetype == TYPE_ARRAY) {
        if (currentToken.type == T_LBRACK) {
            eat(T_LBRACK);
            parseExpression();
            eat(T_RBRACK);

            long lb = sym->typeDesc->arrayInfo.lowerBound;
            genCode1(PC_LDC, lb);
            genCode0(PC_SUB);
            genCode0(PC_ADD);
        }
    }
    // 4) Si c’est un record => descente dans les champs
    else if (sym->basetype == TYPE_RECORD) {
        // On a déjà fait "LDA idx" ci-dessus -> ne pas refaire LDA idx !
        int currentSymIdx = idx;
        BaseType currentBase = TYPE_RECORD;

        // descente dans les champs
        while (currentBase == TYPE_RECORD && currentToken.type == T_DOT) {
            eat(T_DOT);

            if (currentToken.type != T_IDENT) {
                fprintf(stderr, "Record field name expected after '.'\n");
                exit(EXIT_FAILURE);
            }
            char fieldName[MAX_ID_LEN+1];
            strncpy(fieldName, currentToken.text, MAX_ID_LEN);
            fieldName[MAX_ID_LEN] = '\0';
            advance();

            Symbol *recSym = &g_symTable[currentSymIdx];
            RecordInfo *ri = &recSym->typeDesc->recordInfo;

            int offset = -1;
            int fieldTypeIndex = -1;
            for (int i = 0; i < ri->fieldCount; i++) {
                if (strcmp(ri->fields[i].fieldName, fieldName) == 0) {
                    offset = ri->fields[i].offset;
                    fieldTypeIndex = ri->fields[i].typeIndex;
                    break;
                }
            }
            if (offset < 0) {
                fprintf(stderr, "Unknown field '%s' in record '%s'\n",
                        fieldName, recSym->name);
                exit(EXIT_FAILURE);
            }

            genCode1(PC_LDC, offset);
            genCode0(PC_ADD);

            if (fieldTypeIndex >= 0 && fieldTypeIndex < g_symCount) {
                currentBase = g_symTable[fieldTypeIndex].basetype;
                currentSymIdx = fieldTypeIndex;
            } else {
                currentBase = (BaseType)fieldTypeIndex;
            }
        }

        // si array => [index]
        if (currentBase == TYPE_ARRAY && currentToken.type == T_LBRACK) {
            eat(T_LBRACK);
            parseExpression();
            eat(T_RBRACK);

            Symbol *arrSym = &g_symTable[currentSymIdx];
            long lb2 = arrSym->typeDesc->arrayInfo.lowerBound;
            genCode1(PC_LDC, lb2);
            genCode0(PC_SUB);
            genCode0(PC_ADD);
        }
    }

    // 5) Vérifier s’il y a un ':=' => affectation
    if (currentToken.type == T_ASSIGN) {
        eat(T_ASSIGN);
        parseExpression();
        genCode0(PC_STO);
    }
    else {
        // sinon => rien
    }
}

/* if ... then ... [ else ... ] */
static void parseIfStatement(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseIf, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    eat(T_IF);
    parseExpression();
    eat(T_THEN);
    int fjpPos = genCode1(PC_FJP, 0);
    parseStatement();
    if (currentToken.type == T_ELSE) {
        int ujpPos = genCode1(PC_UJP, 0);
        backPatch(fjpPos, g_pcodeCount);
        eat(T_ELSE);
        parseStatement();
        backPatch(ujpPos, g_pcodeCount);
    } else {
        backPatch(fjpPos, g_pcodeCount);
    }
}

/* while <expr> do <statement> */
static void parseWhileStatement(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseWhile, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    eat(T_WHILE);
    int startPC = g_pcodeCount;
    parseExpression();
    eat(T_DO);
    int fjpPos = genCode1(PC_FJP, 0);
    parseStatement();
    genCode1(PC_UJP, startPC);
    backPatch(fjpPos, g_pcodeCount);
}

/* for <ident> := <expr> (to|downto) <expr> do <statement> */
/* for <ident> := <expr> (to|downto) <expr> do <statement> */
/* for <ident> := <expr> (to|downto) <expr> do <statement> */
static void parseForStatement(void) {
    eat(T_FOR);
    if (currentToken.type != T_IDENT) {
        fprintf(stderr, "FOR statement: identifier expected\n");
        exit(EXIT_FAILURE);
    }
    int idx = findSymbol(currentToken.text);
    if (idx < 0) {
        fprintf(stderr, "Undeclared identifier in FOR: %s\n", currentToken.text);
        exit(EXIT_FAILURE);
    }
    long varAddr = g_symTable[idx].address;
    advance();

    eat(T_ASSIGN);
    genCode1(PC_LDA, varAddr);
    parseExpression();
    genCode0(PC_STO);

    int upward = 1;
    if (currentToken.type == T_TO) {
        eat(T_TO);
        upward = 1;
    } else if (currentToken.type == T_DOWNTO) {
        eat(T_DOWNTO);
        upward = 0;
    } else {
        fprintf(stderr, "Expected TO or DOWNTO in for-statement\n");
        exit(EXIT_FAILURE);
    }

    int startPC = g_pcodeCount;
    genCode1(PC_LDA, varAddr);
    genCode0(PC_LDV);
    parseExpression();
    if (upward) {
        genCode0(PC_LE);
    } else {
        genCode0(PC_GE);
    }
    int fjpPos = genCode1(PC_FJP, 0);

    eat(T_DO);
    parseStatement();

    // increment
    genCode1(PC_LDA, varAddr);
    genCode1(PC_LDA, varAddr);
    genCode0(PC_LDV);
    genCode1(PC_LDC, 1);
    if (upward) {
        genCode0(PC_ADD);
    } else {
        genCode0(PC_SUB);
    }
    genCode0(PC_STO);

    genCode1(PC_UJP, startPC);
    backPatch(fjpPos, g_pcodeCount);
}


/* repeat <statements> until <expr> */
static void parseRepeatStatement(void) {
    eat(T_REPEAT);
    // Marquer le début de la boucle
    int startPC = g_pcodeCount;
    do {
        parseStatement();  // Générer les instructions pour le corps de la boucle
        if (currentToken.type == T_SEMI) {
            eat(T_SEMI);  // Consommer les points-virgules entre les instructions
        }
    } while (currentToken.type != T_UNTIL);
    // Consommer "UNTIL" et évaluer l'expression conditionnelle
    eat(T_UNTIL);
    parseExpression(); // Générer les instructions pour l'expression conditionnelle
    // Saut conditionnel si la condition est fausse (retour au début)
    genCode1(PC_FJP, startPC);
}

/* case <expr> of <case-list> [else <stmt>] end */
static void parseCaseStatement(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseCase, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    eat(T_CASE);

    // 1. Créer une variable temporaire pour stocker la valeur de l'expression du case
    int tempVarIdx = insertSymbol("@caseTemp", SYM_VAR, TYPE_INT, NULL);
    printf("[DEBUG] tempVarIdx = %d\n", tempVarIdx);

    // 2. Empiler l'adresse de @caseTemp avant la valeur de l'expression
    genCode1(PC_LDA, g_symTable[tempVarIdx].address);  // Pousse l'adresse de '@caseTemp' sur la pile
    parseExpression();                                  // Pousse la valeur de l'expression sur la pile
    genCode0(PC_STO);                                   // STO: stocke la valeur à l'adresse de '@caseTemp'

    eat(T_OF);

    int outJumpList[128];
    int outCount = 0;

    while (currentToken.type == T_INT_LITERAL) {
        long cval = currentToken.val.ival;  // Valeur du cas actuel
        advance();
        eat(T_COLON);

        // Comparer la valeur stockée dans @caseTemp avec la constante actuelle
        printf("[DEBUG] Preparing to compare @caseTemp (addr %d) with %ld\n", tempVarIdx, cval);
        genCode1(PC_LDA, g_symTable[tempVarIdx].address);  // Pousse l'adresse de '@caseTemp' sur la pile
        genCode0(PC_LDV);              // LDV: charge la valeur de '@caseTemp' sur la pile
        genCode1(PC_LDC, cval);        // Pousse la constante actuelle sur la pile
        genCode0(PC_EQ);               // EQ: compare les deux valeurs (push 1 si égal, 0 sinon)
        int fjpPos = genCode1(PC_FJP, 0);  // FJP: saute à la position 0 si le résultat est faux

        parseStatement();  // Génère les instructions pour ce cas

        outJumpList[outCount++] = genCode1(PC_UJP, 0);  // UJP: saute à la fin du case
        backPatch(fjpPos, g_pcodeCount);  // Corrige le saut conditionnel

        if (currentToken.type == T_SEMI && peekNextToken().type != T_END) {
            eat(T_SEMI);
        }
    }

    if (currentToken.type == T_ELSE) {
        eat(T_ELSE);
        parseStatement();
        if (currentToken.type == T_SEMI) {
            eat(T_SEMI);
        }
    }

    eat(T_END);

    // Corrige les sauts inconditionnels pour pointer à la fin du case
    for (int i = 0; i < outCount; i++) {
        backPatch(outJumpList[i], g_pcodeCount);
    }
}

/* ------------------------------------------------------------------
   8) parseExpression / parseTerm / parseFactor
   ------------------------------------------------------------------ */
static void parseArithmeticExpression(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseArithmetic, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    parseTerm();
    while (currentToken.type == T_PLUS || currentToken.type == T_MINUS) {
        TokenType op = currentToken.type;
        advance();
        parseTerm();
        if (op == T_PLUS) {
            genCode0(PC_ADD);
        } else {
            genCode0(PC_SUB);
        }
    }
}

static void parseExpression(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseExpression, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    parseArithmeticExpression();
    while (currentToken.type == T_EQ || currentToken.type == T_NE ||
           currentToken.type == T_LT || currentToken.type == T_GT ||
           currentToken.type == T_LE || currentToken.type == T_GE) {
        TokenType op = currentToken.type;
        advance();
        parseArithmeticExpression();
        switch(op) {
            case T_EQ:  genCode0(PC_EQ);  break;
            case T_NE:  genCode0(PC_NEQ); break;
            case T_LT:  genCode0(PC_LT);  break;
            case T_GT:  genCode0(PC_GT);  break;
            case T_LE:  genCode0(PC_LE);  break;
            case T_GE:  genCode0(PC_GE);  break;
            default: break;
        }
    }
}

static void parseTerm(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseTerm, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    parseFactor();
    while (currentToken.type == T_STAR || currentToken.type == T_SLASH
        || currentToken.type == T_DIV  || currentToken.type == T_MOD) {
        TokenType op = currentToken.type;
        advance();
        parseFactor();
        if (op == T_STAR) {
            genCode0(PC_MUL);
        } else if (op == T_SLASH || op == T_DIV) {
            genCode0(PC_DIVI);
        } else {
            fprintf(stderr, "Term parse: 'mod' not implemented in skeleton\n");
            exit(EXIT_FAILURE);
        }
    }
}

/*
   parseFactor: gère ident, int, parenthèse, etc.
   Inclut la gestion record/array, en lecture (accès).
   Si c’est une constante => LDC direct (pas LDA).
*/
static void parseFactor(void) {
    fprintf(stderr, "[DEBUG] Entre dans parseFactor, currentToken = %d (%s)\n", currentToken.type, currentToken.text);
    switch (currentToken.type) {

    case T_IDENT: {
        int idx = findSymbol(currentToken.text);
        if (idx < 0) {
            fprintf(stderr, "Undeclared identifier %s\n", currentToken.text);
            exit(EXIT_FAILURE);
        }
        Symbol *sym = &g_symTable[idx];
        advance(); // consomme l'ident

        // Si c'est une constante => LDC
        if (sym->kind == SYM_CONST) {
            genCode1(PC_LDC, sym->ival);
            break; // pas de LDV
        }

        // Sinon, c'est une variable => LDA
       genCode1(PC_LDA, sym->address);

        // descente record / array
        BaseType currentBase = sym->basetype;
        int currentSymIdx = idx;

        // record .field...
        while (currentBase == TYPE_RECORD && currentToken.type == T_DOT) {
            eat(T_DOT);

            if (currentToken.type != T_IDENT) {
                fprintf(stderr, "Record field name expected after '.'\n");
                exit(EXIT_FAILURE);
            }
            char fieldName[MAX_ID_LEN+1];
            strncpy(fieldName, currentToken.text, MAX_ID_LEN);
            fieldName[MAX_ID_LEN] = '\0';
            advance();

            Symbol *recSym = &g_symTable[currentSymIdx];
            RecordInfo *ri = &recSym->typeDesc->recordInfo;

            int offset = -1;
            int fieldTypeIndex = -1;
            for (int i = 0; i < ri->fieldCount; i++) {
                if (strcmp(ri->fields[i].fieldName, fieldName) == 0) {
                    offset = ri->fields[i].offset;
                    fieldTypeIndex = ri->fields[i].typeIndex;
                    break;
                }
            }
            if (offset < 0) {
                fprintf(stderr, "Unknown field '%s' in record '%s'\n",
                        fieldName, recSym->name);
                exit(EXIT_FAILURE);
            }

            genCode1(PC_LDC, offset);
            genCode0(PC_ADD);

            if (fieldTypeIndex >= 0 && fieldTypeIndex < g_symCount) {
                currentBase = g_symTable[fieldTypeIndex].basetype;
                currentSymIdx = fieldTypeIndex;
            } else {
                currentBase = (BaseType)fieldTypeIndex;
            }
        }

        // si array => [index]
        if (currentBase == TYPE_ARRAY && currentToken.type == T_LBRACK) {
            eat(T_LBRACK);
            parseExpression();
            eat(T_RBRACK);

            Symbol *arrSym = &g_symTable[currentSymIdx];
            long lb = arrSym->typeDesc->arrayInfo.lowerBound;
            genCode1(PC_LDC, lb);
            genCode0(PC_SUB);
            genCode0(PC_ADD);
        }

        // LDV
        genCode0(PC_LDV);
        break;
    }

    case T_INT_LITERAL: {
        long v = currentToken.val.ival;
        genCode1(PC_LDC, v);
        advance();
        break;
    }
    case T_REAL_LITERAL: {
        double v = currentToken.val.rval;
        genCodeR(PC_LDC_R, v);
        advance();
        break;
    }
    case T_STRING_LITERAL: {
        fprintf(stderr, "String literal encountered: %s\n", currentToken.text);
        advance();
        break;
    }

    case T_LPAREN: {
        advance(); // consomme '('
        parseExpression();
        eat(T_RPAREN);
        break;
    }

    case T_NOT: {
        fprintf(stderr, "'not' not implemented in factor skeleton\n");
        exit(EXIT_FAILURE);
        break;
    }

    default: {
        fprintf(stderr, "parseFactor error: unexpected token = %d (%s)\n",
                currentToken.type, currentToken.text);
        exit(EXIT_FAILURE);
    }

    } // switch
}
