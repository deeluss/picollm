/* Answer check: an independent test of the model's final answer.
 * Pure C (no graphics) so it can be tested on the PC. */
#ifndef PICO_CHECK_H
#define PICO_CHECK_H

enum { CK_SKIP = 0, CK_OK = 1, CK_BAD = 2 };

#define CK_HOW 40

/* topic index, the problem as the model saw it, the text after "ans: ".
 * how gets a short line (< CK_HOW chars) saying what was checked. */
int chk_answer(int topic, const char *prompt, const char *ans, char *how);

#endif
