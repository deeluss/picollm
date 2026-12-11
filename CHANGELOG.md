# Changelog

## v3.0: PicoLLM Silver

* **New: PicoLLM Silver for the TI-84 Plus Silver Edition** ([silver/README.md](silver/README.md)).
  A 3-layer, 0.22M-parameter model (98% on the 27 topics with the calculator's own integer
  arithmetic), streamed from archive by a Z80 engine with a table-of-squares multiply, the same
  exact calculator split over four Flash App pages, Ask anything, and a 96×64 interface.
  Install `PicoSlvr.8xk`, `PSIL0`-`PSIL4` and `PICOC` (see the Silver README). It takes several
  minutes per problem.
* CE version: unchanged behaviour (the shared calculator source was reorganised so the Silver
  build can split it; all 69,426 calculator tests still match).

## v2.2

* **No more flashing.** Screens are drawn on a hidden second screen and appear all at once when
  they are finished, instead of being cleared and redrawn in front of you on every key press.
  While picoLLM is thinking it still writes straight to the display (that hidden screen holds the
  model's attention cache then).

Update: send `PICOLLM.8xp`, `PICOLLM0.8xv` and `PICOLLM1.8xv` again (or the whole zip).

## v2.1

**Fixes `ERR:MEMORY`.** v2.0 still needed about 116 KB of RAM: besides its 103 KB, LibLoad copies
the graphx and fileioc libraries (about 13 KB) into RAM next to the program. picoLLM now draws
the screen with its own 8-bit routines (`ce/src/gfx.c`; the same pixels as graphx, checked screen
by screen in the simulator) and uses the OS directly for its files, so it loads **no libraries**.

* needs about **108 KB of free RAM** (app 106 KB)
* the CE C libraries (`clibs.8xg`) are **no longer needed**
* answer check: z-score "below" values computed from the rounded z are accepted

Update: send `PICOLLM.8xp`, `PICOLLM0.8xv`, `PICOLLM1.8xv` and `PICOT.8xv` again (or the whole zip).

Requirements: about 108 KB of free RAM (see [ERR:MEMORY](docs/INSTALL.md#if-it-says-errmemory)),
about 660 KB of Archive, and arTIfiCE on OS 5.5 or newer.

## v2.0

**Install:** [beginner guide](docs/INSTALL.md) ·
[⬇ picollm-calculator.zip](https://github.com/deeluss/picollm/releases/latest/download/picollm-calculator.zip).
Send all 14 files again; the new `PICOT.8xv` is required.

### New

* **Answer check.** After solving, picoLLM tests its own answer a second, independent way and
  shows **✓ checked**, **✗ check failed: may be wrong** or **not checked**, with one line saying
  what it did:
  * equations and inequalities: put the answer back in (both sides, boundary, direction)
  * quadratics: both roots give 0, and their sum matches −b/a
  * expand, factor, exponent rules: same value at test points
  * derivatives, integrals, tangent lines, limits: numeric slope, numeric area, value near the point
  * geometry, trig, vectors, statistics, probability: recomputed from the numbers in the problem,
    using 66 formula rules
  * word problems are not checked (their wording varies too much to read reliably)

  On the PC it passes every correct answer (0 false alarms on 9,703 answers) and catches
  9,504 of 9,517 answers with one digit changed.
* **STEPS** (`trace` key on the answer screen). The solution one line at a time, with a progress bar,
  ending on an answer card with the check.
* **Formula sheet** (home screen, last item). 70 formulas in Algebra, Geometry, Trig & Precalc,
  Calculus and Statistics.
* **Better word-problem recognition in Ask anything.** The topic classifier now also learns from
  varied wordings (`wordbank.py`). On 162 hand-written student questions the first guess is right
  87% of the time (was 58%) and the right topic is in the top 3 98% of the time (was 73%).
* **Cleaner, more detailed UI.** Icon menus with subtitles, the time and battery in the title bar,
  card-style input and answer boxes, colored check badges, and a 6th HELP page with the full letter
  map (which key types each letter).

### Fixed

* **Unit vectors were wrong** when the length was a square root: the training data wrote `6/6√2`,
  which the calculator reads as `(6/6)√2`. The generator was fixed and the model fine-tuned for
  6,000 steps; `unit (6,6)` now gives `(√2/2,√2/2)`. The answer check found this bug.
* Graph corner labels no longer get crossed by curves; the unit-circle legend no longer overlaps
  the point label.

### Smaller app

The app is 103 KB (the first v2 build was 121 KB):

* longer text (formulas, help, answer-check rules, topic names) moved into the archived `PICOT`
  AppVar, which takes no RAM
* formula checks became a data table instead of code
* the exact calculator passes its numbers by pointer and dispatches functions by index
* shared helpers in the grapher and checker

All PC tests give the same results as before these changes: the C calculator still matches Python
on 69,426 expressions, the grapher output is byte-identical on its test problems, and the
classifier still matches Python on 1,620 inputs.

## v1.0

First release: the 0.5M-parameter step-by-step solver with exact tool calls, 27 topics,
Ask anything, the grapher, alpha lock setting, HELP and INFO screens.
