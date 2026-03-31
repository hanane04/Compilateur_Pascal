#include "codegen.h"

PInst g_pcode[MAX_PCODE];
int   g_pcodeCount = 0;

int genCode1(PCodeOp op, long a) {
    if (g_pcodeCount >= MAX_PCODE) {
        fatal("P-code buffer overflow");
    }
    g_pcode[g_pcodeCount].op = op;
    g_pcode[g_pcodeCount].a  = a;
    g_pcode[g_pcodeCount].rValue = 0.0;
    return g_pcodeCount++;
}

int genCodeR(PCodeOp op, double r) {
    if (g_pcodeCount >= MAX_PCODE) {
        fatal("P-code buffer overflow");
    }
    g_pcode[g_pcodeCount].op = op;
    g_pcode[g_pcodeCount].a  = 0;
    g_pcode[g_pcodeCount].rValue = r;
    return g_pcodeCount++;
}

int genCode0(PCodeOp op) {
    return genCode1(op, 0);
}

void backPatch(int i, long a) {
    if (i < 0 || i >= g_pcodeCount) {
        fatal("Invalid backpatch index");
    }
    g_pcode[i].a = a;
}

int genCodeS(PCodeOp op, const char *str) {
    if (g_pcodeCount >= MAX_PCODE) {
        fatal("P-code buffer overflow");
    }
    g_pcode[g_pcodeCount].op = op;
    strncpy(g_pcode[g_pcodeCount].str, str, MAX_ID_LEN);
    g_pcode[g_pcodeCount].str[MAX_ID_LEN] = '\0';
    return g_pcodeCount++;
}


void dumpPCode(void) {
    static const char *opNames[] = {
        /* 0 */ "LDA",
        /* 1 */ "LDC",
        /* 2 */ "LDC_R",
        /* 3 */ "LDV",
        /* 4 */ "STO",
        /* 5 */ "ADD",
        /* 6 */ "SUB",
        /* 7 */ "MUL",
        /* 8 */ "DIV",
        /* 9 */ "EQ",
        /* 10 */ "NEQ",
        /* 11 */ "LT",
        /* 12 */ "GT",
        /* 13 */ "LE",
        /* 14 */ "GE",
        /* 15 */ "FJP",
        /* 16 */ "UJP",
        /* 17 */ "PRN",
        /* 18 */ "WRLN",   // <-- maintenant index 18 => "WRLN"
        /* 19 */ "PRN_R",  // <-- index 19 => "PRN_R"
        /* 20 */ "PRS",
        /* 21 */ "HLT"
    };
    for (int i = 0; i < g_pcodeCount; i++) {
        printf("%3d: %s", i, opNames[g_pcode[i].op]);
        switch (g_pcode[i].op) {
        case PC_LDA:
        case PC_LDC:
        case PC_FJP:
        case PC_UJP:
            printf(" %ld", g_pcode[i].a);
            break;
        case PC_LDC_R:
            printf(" %f", g_pcode[i].rValue);
            break;
         case PC_PRS:
             // Afficher la chaîne stockée dans g_pcode[i].str
             printf(" \"%s\"", g_pcode[i].str);
             break;
        default:
            break;
        }
        printf("\n");
    }
}
