/* Graph specification built from a problem (+ the model's answer).
 * Pure C (no graphics) so it can be tested on the PC. */
#ifndef PICO_GSPEC_H
#define PICO_GSPEC_H

#include <stdint.h>

#define G_MAXC   3
#define G_MAXP   32
#define G_MAXSEG 6
#define G_EXPR   96

enum { GK_XY, GK_UNIT, GK_DOTS };
enum { GC_INK, GC_ACCENT, GC_DIM };

typedef struct {
    int kind;
    int ncurve;
    char cexp[G_MAXC][G_EXPR];   /* y = f(x), or "L=R" linear in y when implicit */
    uint8_t implicit[G_MAXC];
    uint8_t ccol[G_MAXC];
    char clabel[G_MAXC][24];
    int npts;
    float px[G_MAXP], py[G_MAXP];
    uint8_t popen[G_MAXP];        /* 1 = open circle (a hole) */
    int nseg;
    float sx0[G_MAXSEG], sy0[G_MAXSEG], sx1[G_MAXSEG], sy1[G_MAXSEG];
    uint8_t sarrow[G_MAXSEG];
    int shade;                    /* shade under curve 0 between sa and sb */
    float sa, sb;
    int ineq_rel;                 /* 0 none, else relation char; shade x where c0 rel c1 */
    int equal_aspect;
    int mark_roots;               /* find intersections of curve 0 and curve 1 (or roots of 0) */
    int mark_extremum;            /* mark vertex of curve 0 */
    float angle;                  /* GK_UNIT: degrees */
    int nvals;                    /* GK_DOTS */
    float vals[24];
    char info[48];
    float xmin, xmax;             /* suggested x window (xmax <= xmin: auto) */
} gspec;

/* values of A..F inside expressions */
extern float g_var[6];

/* evaluate an expression in x (and y) -- NaN on error */
float g_eval(const char *s, float x, float y);

/* curve value at x (handles implicit linear-in-y curves) */
float g_curve(const gspec *g, int c, float x);

/* Build the spec for a topic.  Returns 1 if there is something to plot. */
int g_build(gspec *g, int topic, const char *prompt, const char *answer);

/* intersections of curve 0 with curve 1 (or with y=0) in [x0,x1] */
int g_roots(const gspec *g, float x0, float x1, float *out, int max);

/* vertex (interior min/max) of curve 0 */
int g_extremum(const gspec *g, float x0, float x1, float *xe);

/* automatic window */
void g_window(const gspec *g, float *xmin, float *xmax, float *ymin, float *ymax);

/* 1 if the text reads like a word problem */
int g_wordy(const char *s);

/* numbers -> short text */
void g_fmt(float v, char *out);

#endif
