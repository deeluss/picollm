#ifndef PICO_CALC_H
#define PICO_CALC_H

/* Evaluate a tool expression (PicoLLM charset) and write the result text.
 * prompt supplies the list L (all numbers in the user's question). */
void calc_eval(const char *expr, const char *prompt, char *out, int outsz);

#endif
