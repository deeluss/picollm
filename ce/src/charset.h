/* PicoLLM one-byte character set.
 * ASCII as usual; math symbols live at 0x80+ and have custom glyphs in the
 * calculator font.  tools/export.py writes token text in this encoding. */
#ifndef PICO_CHARSET_H
#define PICO_CHARSET_H

#define CH_PI     0x80  /* π */
#define CH_THETA  0x81  /* θ */
#define CH_SIGMA  0x82  /* σ */
#define CH_SQRT   0x83  /* √ */
#define CH_DEG    0x84  /* ° */
#define CH_PM     0x85  /* ± */
#define CH_APPROX 0x86  /* ≈ */
#define CH_LE     0x87  /* ≤ */
#define CH_GE     0x88  /* ≥ */
#define CH_ARROW  0x89  /* → */

#endif
