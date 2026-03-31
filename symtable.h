#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "common.h"

/* Types for symbols: variables, constants, procedures, etc. */
typedef enum {
    SYM_VAR,
    SYM_CONST,
    SYM_TYPE,
    SYM_PROC,
    SYM_FUNC,
    SYM_NONE
} SymKind;

/* Base types */
typedef enum {
    TYPE_INT,
    TYPE_REAL,
    TYPE_BOOL,
    TYPE_CHAR,
    TYPE_ARRAY,
    TYPE_RECORD,
    TYPE_UNDEFINED
} BaseType;

/* Description des types complexes */
typedef struct {
    long lowerBound;
    long upperBound;
    int  elementTypeIndex; // index dans la symtable
} ArrayInfo;

typedef struct {
    char fieldName[MAX_ID_LEN+1];
    int  typeIndex;   // index du type dans la symtable
    int  offset;      // décalage dans le record
} RecordField;

typedef struct {
    int fieldCount;
    RecordField fields[64]; // Limité à 64 champs
    int recordSize;         // Taille totale
} RecordInfo;

/* Union pour le TypeDescriptor */
typedef union {
    ArrayInfo  arrayInfo;
    RecordInfo recordInfo;
} TypeDescriptor;

/* Structure Symbol */
typedef struct {
    char   name[MAX_ID_LEN+1];
    SymKind kind;
    BaseType basetype;
    long   ival;   /* valeur si c'est une constante */
    double rval;   /* valeur si c'est une constante réelle */
    int    level;  /* niveau lexical si implémenté */
    int    address;/* adresse dans l'activation record ou global */
    TypeDescriptor *typeDesc; // pointeur vers TypeDescriptor pour types complexes
    char str[256];
} Symbol;

/* Déclaration des variables globales */
extern Symbol g_symTable[MAX_SYM_TABLE];
extern int    g_symCount;
extern int globalOffset;

/* Fonctions de gestion de la table des symboles */
int findSymbol(const char *name);

/* Modification : Ajouter TypeDescriptor *typeDesc */
int insertSymbol(const char *name, SymKind kind, BaseType basetype, TypeDescriptor *typeDesc);

int computeTypeSize(BaseType bt, TypeDescriptor *desc);

/* Debug dump de la table */
void dumpSymTable(void);

/* Fonction d'initialisation de la table des symboles */
void initSymTable(void);

#endif /* SYMTABLE_H */
