/* "Ask anything": guess the topic of free-form text (PICOC AppVar). */
#ifndef PICO_CLASSIFY_H
#define PICO_CLASSIFY_H

#include <stdint.h>

/* blob = PICOC data.  Returns 0 if it looks valid. */
int cls_init(const uint8_t *blob);

/* Top-3 topics and their probabilities (0..100) for text (lowercase, PicoLLM charset). */
void cls_top3(const char *text, int *topic, int *pct);

/* Copy text without leading command words ("derivative of", "factor") into out,
 * but only when what is left is pure math. */
void cls_strip(const char *text, char *out, int outsz);

#endif
