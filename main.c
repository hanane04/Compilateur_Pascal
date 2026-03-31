#include "common.h"
#include "lexer.h"
#include "parser.h"
#include "symtable.h"
#include "codegen.h"
#include "vm.h"

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <source.pas>\n", argv[0]);
        return 1;
    }

        initSymTable();

    /* 1. Initialize the lexer with the input file */
    initLexer(argv[1]);
debugPrintTokenType();

    /* 2. Parse the program => fill symbol table => generate P-code */
    parseProgram();

    /* 3. Optionally dump symbol table: */
    dumpSymTable();

    /* 4. Dump the generated P-code: */
    printf("\nGenerated P-code:\n");
    dumpPCode();

    /* 5. Run the P-code in a small VM: */
    printf("\nRunning P-code...\n");
    runPCode();
    /* 6. Cleanup. */
    closeLexer();
    return 0;
}
