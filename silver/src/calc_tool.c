/* PicoLLM Silver: the engine's tool call, on the calculator's first page. */
#include "calc.h"
void se_tool(const char *expr, const char *prompt, char *out, int outsz) { calc_eval(expr, prompt, out, outsz); }
