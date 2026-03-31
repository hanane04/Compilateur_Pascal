#ifndef CODEGEN_H
#define CODEGEN_H

#include "common.h"

/* Mnemonics for our small P-code machine. */
typedef enum {
    PC_LDA,  /* load address */
    PC_LDC,  /* load constant (int) */
    PC_LDC_R,/* load real constant (double) - optional for an extended machine */
    PC_LDV,  /* load value from address */
    PC_STO,  /* store top of stack to address */
    PC_ADD,  /* add */
    PC_SUB,
    PC_MUL,
    PC_DIVI, /* integer division or real division? Simplify for example. */
    PC_EQ,
    PC_NEQ,
    PC_LT,
    PC_GT,
    PC_LE,
    PC_GE,
    PC_FJP,  /* false jump */
    PC_UJP,  /* unconditional jump */
    PC_PRN,  /* print top of stack as integer (for debug) */
    PC_WRLN,
    PC_PRN_R,/* print top of stack as real (optional) */
    PC_PRS,  /* print string */
    PC_HLT
} PCodeOp;

typedef struct {
    PCodeOp op;
    double   rValue; /* if we want to store real constant or integer in same union */
    long     a;      /* general operand (address or int constant or jump label) */
    char     str[MAX_ID_LEN + 1]; /* pour stocker une chaîne littérale */
} PInst;

/* The code array */
extern PInst g_pcode[MAX_PCODE];
extern int   g_pcodeCount;

/* Generate an instruction with an operand (like LDA, LDC, FJP, UJP). */
int genCode1(PCodeOp op, long a);

/* Generate an instruction with a real operand (like LDC_R). */
int genCodeR(PCodeOp op, double r);

/* Generate a no-operand instruction (like ADD, SUB, PRN). */
int genCode0(PCodeOp op);

int genCodeS(PCodeOp op, const char *str);

/* Patch instruction i with operand a (useful for backpatching jumps). */
void backPatch(int i, long a);

/* Dump the code to stdout or to a file. */
void dumpPCode(void);

#endif /* CODEGEN_H */
