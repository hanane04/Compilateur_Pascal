#include "vm.h"

static long stack[STACK_SIZE];
static long memory[MAX_SYM_TABLE] = {0};  // Separate memory for variable storage
static int  sp = -1; /* stack pointer */

void runPCode(void) {
    int pc = 0;
    while (1) {
        PInst *inst = &g_pcode[pc];
        switch (inst->op) {
        case PC_LDA:
            stack[++sp] = inst->a;
            printf("[DEBUG LDA] Pushing address %ld onto stack\n", inst->a);
            pc++;
            break;
        case PC_LDC:
            stack[++sp] = inst->a;
            printf("[DEBUG LDC] Pushing constant %ld onto stack\n", inst->a);
            pc++;
            break;
        case PC_LDC_R:
            stack[++sp] = 0; // Placeholder pour réels (vous pourriez avoir une pile différente)
            // Stockez la valeur réelle dans une zone dédiée ou utilisez un autre mécanisme
            printf("[DEBUG LDC_R] Pushing real constant %f onto stack\n", inst->rValue);
            pc++;
            break;
        case PC_LDV: {
            long addr = stack[sp--];
            printf("[DEBUG LDV] Loading value from address %ld (memory[%ld] = %ld)\n", addr, addr, memory[addr]);
            stack[++sp] = memory[addr];  // Load value from separate memory
            pc++;
            break;
        }
        case PC_STO: {
            if (sp < 1) {
                fprintf(stderr, "Runtime error: Stack underflow on STO\n");
                exit(EXIT_FAILURE);
            }
            long val = stack[sp--];
            long addr = stack[sp--];
            if (addr < 0 || addr >= MAX_SYM_TABLE) {
                fprintf(stderr, "Runtime error: invalid memory address %ld\n", addr);
                exit(EXIT_FAILURE);
            }
            memory[addr] = val;
            fprintf(stderr, "[VM] STO: Storing %ld at address %ld\n", val, addr);
            pc++;
            break;
        }
        case PC_ADD: {
            long b = stack[sp--];
            long a = stack[sp--];
            stack[++sp] = a + b;
            printf("[DEBUG ADD] %ld + %ld = %ld\n", a, b, a + b);
            pc++;
            break;
        }
        case PC_SUB: {
            long b = stack[sp--];
            long a = stack[sp--];
            stack[++sp] = a - b;
            printf("[DEBUG SUB] %ld - %ld = %ld\n", a, b, a - b);
            pc++;
            break;
        }
        case PC_MUL: {
            long b = stack[sp--];
            long a = stack[sp--];
            stack[++sp] = a * b;
            printf("[DEBUG MUL] %ld * %ld = %ld\n", a, b, a * b);
            pc++;
            break;
        }
        case PC_DIVI: {
            long b = stack[sp--];
            long a = stack[sp--];
            if (b == 0) {
                fprintf(stderr, "Runtime error: division by zero\n");
                exit(EXIT_FAILURE);
            }
            stack[++sp] = a / b;
            printf("[DEBUG DIVI] %ld / %ld = %ld\n", a, b, a / b);
            pc++;
            break;
        }
        case PC_EQ: {
            long b = stack[sp--];
            long a = stack[sp--];
            stack[++sp] = (a == b) ? 1 : 0;
            printf("[DEBUG EQ] %ld == %ld ? %ld\n", a, b, stack[sp]);
            pc++;
            break;
        }
        case PC_NEQ: {
            long b = stack[sp--];
            long a = stack[sp--];
            stack[++sp] = (a != b) ? 1 : 0;
            printf("[DEBUG NEQ] %ld != %ld ? %ld\n", a, b, stack[sp]);
            pc++;
            break;
        }
        case PC_LT: {
            long b = stack[sp--];
            long a = stack[sp--];
            stack[++sp] = (a < b) ? 1 : 0;
            printf("[DEBUG LT] %ld < %ld ? %ld\n", a, b, stack[sp]);
            pc++;
            break;
        }
        case PC_GT: {
            long b = stack[sp--];
            long a = stack[sp--];
            stack[++sp] = (a > b) ? 1 : 0;
            printf("[DEBUG GT] %ld > %ld ? %ld\n", a, b, stack[sp]);
            pc++;
            break;
        }
        case PC_LE: {
            long b = stack[sp--];
            long a = stack[sp--];
            stack[++sp] = (a <= b) ? 1 : 0;
            printf("[DEBUG LE] %ld <= %ld ? %ld\n", a, b, stack[sp]);
            pc++;
            break;
        }
        case PC_GE: {
            long b = stack[sp--];
            long a = stack[sp--];
            stack[++sp] = (a >= b) ? 1 : 0;
            printf("[DEBUG GE] %ld >= %ld ? %ld\n", a, b, stack[sp]);
            pc++;
            break;
        }
        case PC_FJP: {
            long cond = stack[sp--];
            printf("[DEBUG FJP] Condition %ld is false? %s\n", cond, !cond ? "Yes" : "No");
            if (!cond) {
                pc = inst->a;
            } else {
                pc++;
            }
            break;
        }
        case PC_UJP:
            printf("[DEBUG UJP] Unconditional jump to %ld\n", inst->a);
            pc = inst->a;
            break;
        case PC_PRN: {
            long val = stack[sp--];
            printf("%ld", val);
            pc++;
            break;
        }
        case PC_WRLN:
            printf("\n");
            pc++;
            break;
        case PC_PRN_R:
            /* Non implémenté */
            pc++;
            break;
        case PC_PRS:
            printf("%s\n", inst->str); // Affiche la chaîne stockée
            pc++;
            break;
        case PC_HLT:
            return;
        default:
            fprintf(stderr, "Unknown P-code instruction at pc=%d\n", pc);
            exit(EXIT_FAILURE);
        }
    }
}

