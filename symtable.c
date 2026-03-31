#include "symtable.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

int globalOffset = 0;

Symbol g_symTable[MAX_SYM_TABLE];
int    g_symCount = 0;

/* Fonction de recherche d'un symbole dans la table */
int findSymbol(const char *name) {
    fprintf(stderr, "[DEBUG findSymbol] Searching for symbol: %s\n", name);
    for (int i = 0; i < g_symCount; i++) {
        if (strcmp(g_symTable[i].name, name) == 0) {
            fprintf(stderr, "[DEBUG findSymbol] Found symbol %s at index %d\n", name, i);
            return i;
        }
    }
    fprintf(stderr, "[DEBUG findSymbol] Symbol %s not found\n", name);
    return -1;  // Not found
}

/* Fonction d'insertion d'un symbole dans la table */
int insertSymbol(const char *name, SymKind kind, BaseType basetype, TypeDescriptor *typeDesc) {
    if (g_symCount >= MAX_SYM_TABLE) {
        fprintf(stderr, "Erreur : dépassement de la table des symboles.\n");
        exit(EXIT_FAILURE);
    }
    strncpy(g_symTable[g_symCount].name, name, MAX_ID_LEN);
    g_symTable[g_symCount].name[MAX_ID_LEN] = '\0';
    g_symTable[g_symCount].kind = kind;
    g_symTable[g_symCount].basetype = basetype;
    g_symTable[g_symCount].ival = 0;
    g_symTable[g_symCount].rval = 0.0;
    g_symTable[g_symCount].str[0] = '\0';
    g_symTable[g_symCount].typeDesc = typeDesc;

    /* Assign address */
    if (kind == SYM_VAR && basetype == TYPE_ARRAY) {
        if (typeDesc == NULL) {
            fprintf(stderr, "Erreur : TypeDescriptor manquant pour le type array.\n");
            exit(EXIT_FAILURE);
        }
        int size = computeTypeSize(basetype, typeDesc);
        g_symTable[g_symCount].address = globalOffset;
        globalOffset += size;
        fprintf(stderr, "[DEBUG allocateAddress] Allocating array of size %d at address %d\n", size, g_symTable[g_symCount].address);
    }
    else if (kind == SYM_VAR || kind == SYM_CONST) {
        // Simple type
        g_symTable[g_symCount].address = globalOffset;
        globalOffset += 1;
        fprintf(stderr, "[DEBUG allocateAddress] Allocating size 1 at address %d\n", g_symTable[g_symCount].address);
    }
    else {
        // Types comme SYM_TYPE n'ont pas d'adresse
        g_symTable[g_symCount].address = -1;
    }

    fprintf(stderr, "[DEBUG insertSymbol] Inserted symbol %s with kind %d and basetype %d at index %d, address=%d\n",
            name, kind, basetype, g_symCount, g_symTable[g_symCount].address);
    return g_symCount++;
}

/* Fonction pour calculer la taille d'un type */
int computeTypeSize(BaseType bt, TypeDescriptor *desc) {
    if (bt == TYPE_INT || bt == TYPE_BOOL || bt == TYPE_REAL || bt == TYPE_CHAR) {
        return 1;
    }
    else if (bt == TYPE_ARRAY) {
        if (desc == NULL) {
            fprintf(stderr, "Erreur : TypeDescriptor manquant pour TYPE_ARRAY.\n");
            exit(EXIT_FAILURE);
        }
        ArrayInfo *ai = &desc->arrayInfo;
        int len = ai->upperBound - ai->lowerBound + 1;
        if (ai->elementTypeIndex < 0 || ai->elementTypeIndex >= g_symCount) {
            fprintf(stderr, "Erreur: elementTypeIndex invalide dans computeTypeSize\n");
            exit(EXIT_FAILURE);
        }
        Symbol *elemSym = &g_symTable[ai->elementTypeIndex];
        int elemSize = computeTypeSize(elemSym->basetype, elemSym->typeDesc);
        return len * elemSize;
    }
    else if (bt == TYPE_RECORD) {
        if (desc == NULL) {
            fprintf(stderr, "Erreur : TypeDescriptor manquant pour TYPE_RECORD.\n");
            exit(EXIT_FAILURE);
        }
        RecordInfo *ri = &desc->recordInfo;
        return ri->recordSize;
    }
    // Cas non géré
    return 1;
}

/* Fonction pour afficher la table des symboles (pour le débogage) */
void dumpSymTable(void) {
    printf("Symbol Table:\n");
    for (int i = 0; i < g_symCount; i++) {
        Symbol sym = g_symTable[i];
        printf("Index %d: Name=%s, Kind=%d, BaseType=%d, Address=%d\n",
               i, sym.name, sym.kind, sym.basetype, sym.address);
    }
}

/* Fonction d'initialisation de la table des symboles */
void initSymTable(void) {
    fprintf(stderr, "[DEBUG initSymTable] Initialisation de la table des symboles.\n");
    /* Insérer les types de base */
    insertSymbol("integer", SYM_TYPE, TYPE_INT, NULL);
    insertSymbol("real", SYM_TYPE, TYPE_REAL, NULL);
    insertSymbol("boolean", SYM_TYPE, TYPE_BOOL, NULL);
    insertSymbol("char", SYM_TYPE, TYPE_CHAR, NULL);

    /* Ajouter d'autres types de base si nécessaire */
    fprintf(stderr, "[DEBUG initSymTable] Table des symboles initialisée avec les types de base.\n");
}
