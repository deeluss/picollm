# PicoLLM Silver

![PicoLLM Silver solving x^2-5x+6=0](../docs/screens/silver_answer.png)

PicoLLM for the **TI-84 Plus Silver Edition** (it should also run on a TI-84 Plus or
TI-83 Plus Silver Edition with about 350 KB of archive free; only the 84 Plus SE layout was
checked). The same idea as the CE version: a tiny language
model writes the solution step by step and calls an exact calculator for the arithmetic.
It runs as an ordinary Flash App, so no jailbreak and no extra libraries are needed.

The Silver Edition has a 15 MHz Z80, 24 KB of free RAM and a 96×64 screen, so this is a
smaller model and a simpler interface than the CE version:

| | CE version | Silver |
|---|---|---|
| model | 4 layers, d = 128, about 0.49 M weights | 3 layers, d = 96, 0.22 M weights |
| context | 256 tokens | 160 tokens (97.8% of solutions fit) |
| accuracy (27 topics) | 100% on 2,700 tests | 98% (PC run of the exact Z80 arithmetic) |
| speed | 0.5–1.5 s per token | about 4–5 s per token: a short quadratic takes about 7 minutes |
| extras | grapher, answer check, steps, formulas | solve and Ask anything |

## Install

You need TI Connect CE (it works with the TI-84 Plus family too) and these files from the
release:

* `PicoSlvr.8xk` — the app (7 Flash pages)
* `PSIL0.8xv` … `PSIL4.8xv` — the model (237 KB, must go to **Archive**)
* `PICOC.8xv` — the topic classifier for Ask anything (same file as the CE version, Archive)

1. Connect the calculator, open TI Connect CE, **Calculator Explorer**.
2. Drag all seven files onto the calculator. Send the `.8xv` files to **Archive**.
3. On the calculator press **APPS**, pick **PicoSlvr**.

The app needs about **23 KB of free RAM** while it runs (a fresh calculator has 24 KB).
If it says "Not enough RAM", archive or delete programs and lists (2nd MEM, 2: Mem Mgmt).

## Use

* **1 Ask anything**: type the problem, ENTER. The app guesses the topic; confirm it.
* **2 Choose a topic**: pick one of 27 topics, then type the problem.
* Typing starts in letters (`[abc]`); ALPHA switches to numbers (`[123]`) and back. In
  numbers, X,T,θ,n types x and STO→ types `=`.
* **Y=** (or any key in the top row) opens the **symbol picker** in either mode: every symbol
  the model knows (`= , ( ) + - * / ^ . < > ≤ ≥ ≈ ± π √ ° θ σ ! % | : ? ' →`) and shortcuts
  such as `log(`, `x=`, `f(x)=`, `mean=`, `sd=`, `opp=`, `ncr`. Arrows move, ENTER inserts.
  DEL deletes, CLEAR clears.
* While it solves, the screen shows the steps as they are written. CLEAR stops.
  Afterwards ▲▼ scroll, CLEAR goes back.

## How it fits

* The weights stay in archive. The engine maps their flash page into memory bank B
  (port 7) with interrupts off and runs the dot products from there; products come from
  a table of quarter squares, one lookup per weight (`src/kern.asm`).
* Everything that changes lives in one block of user RAM at $9D95 (`InsertMem`):
  key/value caches, the square table at exactly $C000, buffers, and the app's own stack.
* The app is seven 16 KB pages: interface, engine, four for the calculator
  (`ce/src/calc.c` split by `CALC_PAGE`, unchanged on the CE and PC), classifier. Pages
  call each other through a small routine copied to RAM (`src/tramp.asm`) that switches
  bank A, so ordinary C calls work across pages; `src/pjmp.asm` makes the calculator's
  error exits (longjmp) page-safe too.

## Status

Tested in simulation: the Z80 engine gives byte-identical solutions to the PC engine, and the
whole app (all seven pages, the model in archive, menus, typing, solving, scrolling, quitting)
runs in z88dk-ticks with a model of the TI-OS. The TI-OS behaviour it relies on (app pages
counting down, archive entry layout, port 7 paging, running code from RAM page 1) follows WikiTI.
Report problems on a real calculator as GitHub issues.

## Build and test

* `python export_se.py ckpt_se/pico_se.pt out_se` — quantize and pack the model.
* `powershell -File silver\build.ps1` — z88dk (unpacked on a short path such as
  `%TEMP%\z88`) builds and signs `silver\bin\PicoSlvr.8xk`. It checks that every page fits
  and that the calculator pages agree on where their shared variables are.
* `host\engine_se_driver.exe out_se` with `PICO_ENGINE=engine_se_driver python
  eval_engine.py out_se` — the Silver engine on a PC, bit for bit the Z80 arithmetic.
* `silver\test\run_ticks.ps1` — the engine compiled for the Z80 and run in z88dk-ticks
  with a model of the TI's flash banking; its output must equal the PC engine's.
* `silver\test\run_hle.ps1 "<keys>"` — the whole app in z88dk-ticks with a small model
  of the TI-OS (bcalls, archive, keys); saves every screen as an image.
