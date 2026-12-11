#ifndef SE_CLS_H
#define SE_CLS_H
#include <stdint.h>
int cls_init(void);
void cls_top3(const char *text, uint16_t *counts, int *topic, int *pct);
void cls_strip(const char *text, char *out, int outsz);
#endif
