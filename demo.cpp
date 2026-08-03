/*
 * eval‑h interactive demo
 * Usage: input math expressions to evaluate, type "quit" to terminate program.
 * Compile together with eval.h to build executable.
 */
#include "eval.h"
#include <stdio.h>
#include <string.h>

int main() {
    char buf[256];
    // Program startup prompt
    printf("eval-h demo, type expression, input quit to exit.\n");

    while(1) {
        // Show input prompt
        printf("> ");
        // Read one line input, terminate loop on EOF
        if(!fgets(buf, sizeof(buf), stdin)) break;

        // Remove trailing newline character from input buffer
        buf[strcspn(buf, "\n")] = '\0';

        // Exit loop if user types "quit"
        if(strcmp(buf, "quit") == 0) {printf("exit.\n"); break;}

        // Evaluate expression using double precision mode
        double res = eval<double>(buf);

        // Check parsing / calculation status
        if(errorcode != EvOK) {printf("error, code = %d\n", errorcode);}
        else {printf("= %.16f\n", res);}
    }
    return 0;
}
