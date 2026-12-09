/* Host test driver: reads "expr\tprompt\n" lines (PicoLLM charset bytes) on
 * stdin and prints the calc_eval result for each line. */
#include <stdio.h>
#include <string.h>

#include "../ce/src/calc.h"

int main(void) {
    static char line[4096];
    char out[128];
    while (fgets(line, sizeof line, stdin)) {
        char *tab, *nl;
        nl = strchr(line, '\n');
        if (nl) *nl = 0;
        nl = strchr(line, '\r');
        if (nl) *nl = 0;
        tab = strchr(line, '\t');
        if (!tab) continue;
        *tab = 0;
        calc_eval(line, tab + 1, out, sizeof out);
        fputs(out, stdout);
        fputc('\n', stdout);
    }
    return 0;
}
