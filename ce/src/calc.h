#ifndef PICO_CALC_H
#define PICO_CALC_H

/* Evaluate a tool expression (PicoLLM charset) and write the result text.
 * prompt supplies the list L (all numbers in the user's question). */
void calc_eval(const char *expr, const char *prompt, char *out, int outsz);

/* a float the way the tool writes decimals: up to 3 places, e notation from 1e7 */
void calc_fmt(float x, char *out);

/* the numbers in a prompt (the list L), as floats; returns how many */
int calc_nums(const char *s, float *out, int max);

#endif
