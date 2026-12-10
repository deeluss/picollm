/* STEPS view: the solution revealed one line at a time. */
#ifndef PICO_STEPS_H
#define PICO_STEPS_H

#include <stdint.h>

void steps_reset(void);
void steps_add(char c, uint8_t color);   /* every character the model writes, as shown */
int steps_count(void);
void steps_show(const char *prompt, const char *topic, const char *ans, int code, const char *how);
void steps_check_line(int x, int y, int code, const char *how);
void steps_answer_card(int y, const char *ans, int code, const char *how);

#endif
