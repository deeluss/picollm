#ifndef SIM_FILEIOC_H
#define SIM_FILEIOC_H
#include <stddef.h>
#include <stdint.h>
uint8_t ti_Open(const char *name, const char *mode);
int ti_Close(uint8_t h);
size_t ti_Read(void *p, size_t sz, size_t n, uint8_t h);
size_t ti_Write(const void *p, size_t sz, size_t n, uint8_t h);
void *ti_GetDataPtr(uint8_t h);
#endif
