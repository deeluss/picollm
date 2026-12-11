/* PicoLLM Silver: the float names the shared C code uses, mapped onto
 * z88dk's math32 library (IEEE single precision; double is the same type). */
#ifndef PICO_Z80COMPAT_H
#define PICO_Z80COMPAT_H
#include <math.h>
#include <stdint.h>
#ifndef INT64_MAX
#define INT64_MAX 0x7FFFFFFFFFFFFFFFLL
#endif
#define sqrtf(x) sqrt(x)
#define expf(x) exp(x)
#define logf(x) log(x)
#define log10f(x) log10(x)
#define powf(x, y) pow(x, y)
#define sinf(x) sin(x)
#define cosf(x) cos(x)
#define tanf(x) tan(x)
#define asinf(x) asin(x)
#define acosf(x) acos(x)
#define atanf(x) atan(x)
#define atan2f(y, x) atan2(y, x)
#define fabsf(x) fabs(x)
#define floorf(x) floor(x)
#define ceilf(x) ceil(x)
#define roundf(x) round(x)
#endif

/* setjmp/longjmp that also restore the Flash App page and the far-call stack
 * (silver/src/far.asm): calc.c's error exits cross pages. */
typedef unsigned char pjmp_buf[9];
int psetjmp(pjmp_buf b);
void plongjmp(pjmp_buf b, int v);
#undef setjmp
#undef longjmp
#define jmp_buf pjmp_buf
#define setjmp(b) psetjmp(b)
#define longjmp(b, v) plongjmp(b, v)
