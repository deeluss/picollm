# picoLLM

Tiny language models that solve grade 9–12 math problems step by step, **entirely on a
graphing calculator**: no internet, no PC. Two programs, one for each kind of TI-84 Plus:

| | **picoLLM** (CE) | **PicoLLM Silver** |
|---|---|---|
| Calculator | **TI-84 Plus CE** (color screen) | **TI-84 Plus Silver Edition** (black and white) |
| | ![picoLLM on the TI-84 Plus CE](docs/screens/answer.png) | ![PicoLLM Silver on the TI-84 Plus Silver Edition](docs/screens/silver_answer.png) |
| Model | ~490K parameters | 220K parameters |
| Accuracy (27 topics) | 100% (2,700 tests) | 98% |
| Speed | 30–90 s per problem | several minutes per problem |
| Extras | grapher, answer check, step-by-step view, formula sheet | solve, Ask anything, symbol picker |
| Download | [latest release](https://github.com/deeluss/picollm/releases/latest) | [v3.0 release](https://github.com/deeluss/picollm/releases/tag/v3.0) (`picollm-silver.zip`) |
| Install guide | [docs/INSTALL.md](docs/INSTALL.md) | [silver/README.md](silver/README.md) |

Jump to: [picoLLM for the CE](#picollm-for-the-ti-84-plus-ce) ·
[PicoLLM Silver](#picollm-silver-for-the-ti-84-plus-silver-edition)

## picoLLM for the TI-84 Plus CE

A ~490K-parameter transformer running on the **TI-84 Plus CE** (48 MHz eZ80, 150 KB of RAM).

* **27 topics** across Algebra, Geometry, Precalc & Trig, Calculus and Statistics, plus
  **Ask anything** (type a question your own way; a small classifier picks the topic).
* **Exact math tool:** the model writes `«expr»` and the calculator evaluates it with exact
  fractions, radicals and special-angle trig.
* **Built-in grapher** for equations, inequalities, systems, parabolas, derivatives,
  integrals, tangent lines, limits, vectors, the unit circle and data.
* **Answer check:** every answer is tested a second, independent way on the calculator
  (plug the solution back in, numeric derivative/integral, or recompute the formula) and marked
  **✓ checked**, **✗ check failed** or **not checked** (word problems).
* **STEPS:** walk through the solution one line at a time, then see the answer and its check.
* **Formula sheet:** 70 formulas in 5 subjects, on the calculator.
* **Accuracy:** 2,700 of 2,700 fresh problems right **(100%)** (2,678 matched the reference
  exactly; the other 22 were z-scores that added or left out the optional "below" probability),
  measured on a PC with the exact C engine, int8 weights and C math tool that run on the calculator.

**What's new in v2:** answer check, step-by-step view, formula sheet, better word-problem
topic guessing, a cleaner UI with clock and battery, and a fixed model. The app was also slimmed
so it fits in RAM: it now draws the screen itself, so no extra libraries get copied into RAM
(and you no longer need to send `clibs.8xg`). See [CHANGELOG.md](CHANGELOG.md).

PicoLLM writes the solution steps itself. When it needs an exact number it writes a
tool call such as `«(-5)^2-4*1*6»`. The calculator then computes the call with exact
fractions and radicals and hands the result back to the model, the same way large LLMs use tools.

```
2x^2-19x+24=0
a=2,b=-19,c=24
d=b^2-4ac=(-19)^2-4*2*24=169
-b=-(-19)=19, 2a=2*2=4
√d=√(169)=13
x=(19+13)/4=8
x=(19-13)/4=3/2
ans: x=8,x=3/2
```

### Screens (CE)

| Home | Answer + check | Step by step |
|---|---|---|
| ![home](docs/screens/home.png) | ![answer](docs/screens/answer.png) | ![steps](docs/screens/steps.png) |
| **Ask anything** | **Formula sheet** | **Graph** |
| ![topic guess](docs/screens/ask_anything.png) | ![formulas](docs/screens/formulas.png) | ![graph](docs/screens/graph.png) |
| **HELP: letter keys** | **The check catching a wrong answer** (the v1 model's unit-vector bug) | |
| ![letters](docs/screens/letters.png) | ![check failed](docs/screens/check_failed.png) | |

(Rendered by the PC simulator in `host/sim/`, which runs the real app code and model.)

### Put it on your calculator (CE)

**New to this? Follow the [step-by-step install guide](docs/INSTALL.md)** (what to download,
with direct links, and how to send it). The short version:

**[⬇ Download picoLLM (one zip)](https://github.com/deeluss/picollm/releases/latest/download/picollm-calculator.zip)**,
or take the files from [`release/`](release/). Send these with **TI Connect CE**:

| File | What it is | Where |
|---|---|---|
| `PICOLLM.8xp` + `PICOLLM0.8xv` + `PICOLLM1.8xv` | the app (106 KB, loads into RAM) | **Archive** |
| `PICOT.8xv` | the app's text: formulas, help, answer-check rules (11 KB) | **Archive** |
| `PICOC.8xv` | Ask-anything topic classifier (27 KB) | **Archive** |
| `PICOM.8xv` | model metadata + tokenizer (26 KB) | **Archive** |
| `PICOW0.8xv` … `PICOW7.8xv` | model weights (480 KB) | **Archive** |

picoLLM does not use the CE C libraries (`clibs.8xg`); it draws the screen with its own code.
Settings are saved in a small `PICOSET` AppVar the app creates.

**OS 5.5 and newer** block assembly/C programs. Install the free **arTIfiCE** jailbreak
(and optionally the Cesium shell) first. On OS 5.4 and older, run it from the
`prgm` menu (or `Asm(prgmPICOLLM)`).

Storage used: about 660 KB of Archive. While running, the 106 KB app is loaded into RAM, so
**about 108 KB of RAM must be free** (`2nd` `mem` `2` `1` shows it). Archived files take no RAM;
if you get `ERR:MEMORY`, see [freeing RAM](docs/INSTALL.md#if-it-says-errmemory). The attention
cache sits in spare screen memory.

### Using it

1. **Home:** **Ask anything**, a group (Algebra … Statistics) and then a topic, or the
   **Formula sheet**. The title bar shows the time and battery. HELP shows the keys (page 6 is the
   full letter map); INFO shows the model's stats; **SET** has the **Alpha lock** switch
   (when ON, typing starts in letters and `alpha` flips between ABC and 123).
2. **ASK:** type the problem. **EXAMPLE** fills in an example you can edit; `math` opens a
   symbol picker. The title bar shows ABC / 123 / 2ND.
3. **Ask anything:** type it your own way (`derivative of 3x^4`, `factor x^2+5x+6`,
   `distance between (1,2),(4,6)`, or a word problem). picoLLM shows its top 3 topic guesses
   with confidence; press SOLVE (or pick another with the arrows).
4. **THINKING:** steps stream in, with a stats strip: tokens, tool calls, seconds per token,
   elapsed time, context used and a speed sparkline. **STOP** or `clear` stops it.
5. **ANSWER:** the answer is boxed, with the answer check under it. **NEW**, **EDIT**, **MENU**,
   **STEPS**, and **GRAPH** on the `graph` key when the problem can be plotted.
6. **STEPS:** one step at a time (`↓`/`enter` next, `↑` back, **ALL** jumps to the end), then the
   answer card with its check.
7. **GRAPH:** shows equations (both sides and their intersection), inequalities (shaded solution),
   systems, lines, parabolas (roots and vertex), functions, f with f′, integrals (shaded area),
   tangent lines, limits (open-circle hole), points with midpoint, vectors, the unit circle,
   dot plots of data and the normal curve for z-scores. Arrows pan; **IN**, **OUT**, **FIT** and
   **TRACE** work like the TI grapher.

**Buttons:** the bottom row sits over `y=` `window` `zoom` `trace` `graph`, and each button
names its key. You can also press `↓` from the last item to move into the row, use `←` `→`
to choose and press `enter`.

**Files:** `PICOLLM.8xp` is a small launcher that loads `PICOLLM0` and `PICOLLM1` (the app,
106 KB) into RAM. `PICOT` holds the app's longer text (it stays in Archive), `PICOC` is the
Ask-anything topic classifier, and `PICOM` and `PICOW0`–`PICOW7` are the model. Send all of
them to Archive.

#### Key map (ASK screen)

| Type | Key | Type | Key |
|---|---|---|---|
| `=` | `sto→` | `x` | `X,T,θ,n` |
| letters | `alpha` + the key with that green letter (`alpha` `math` = a; HELP page 6) | alpha lock | `2nd` `alpha`, or SET → Alpha lock |
| symbols | `math` (picker) | `<` `>` `≤` `≥` | `math` or `2nd` `math` |
| `^2` | `x²` | `√(` | `2nd` `x²` |
| `π` | `2nd` `^` | `°` | `2nd` `apps` |
| `!` | `x⁻¹` | `sin(` `log(` `ln(` … | their keys (`2nd` for inverses) |
| delete | `del` | clear / back | `clear` |

#### Input formats

| Topic | Example | Topic | Example |
|---|---|---|---|
| Linear equations | `3x-7=11` | Pythagorean thm | `a=3,b=4`  `a=5,c=13` |
| Inequalities | `2x+5<13` | Area & perimeter | `circle r=5`  `rectangle 5,8` |
| Systems | `2x+y=7,x-y=2` | Volume & surface | `cylinder r=2,h=5`  `sphere r=3` |
| Slope & lines | `(1,2),(3,8)`  `m=2,(1,3)`  `2x+3y=6` | Distance & midpt | `(1,2),(4,6)` |
| Expand | `(x+3)(x-5)` | Angles & polygons | `triangle 50,60`  `polygon n=8` |
| Factoring | `x^2+5x+6`  `2x^2+7x+3` | Similar figures | `3/5=x/20` |
| Quadratics | `x^2-5x+6=0`  `vertex x^2-4x+3` | Right-tri trig | `a=30,hyp=10,opp=?` |
| Exponents & logs | `2^x=32`  `log(2,x)=5`  `x^3*x^4` | Unit circle | `cos(135)`  `rad 150` |
| Functions | `f(x)=2x+1,f(3)`  `f(x)=3x-2,inverse` | Sequences | `2,5,8,a20`  `3,6,12,s8` |
| Limits | `x=2,(x^2-4)/(x-2)`  `x=inf,(3x^2+1)/(x^2-5)` | Law sin/cos | `a=5,b=7,c=60°,find side c` |
| Derivatives | `3x^4-2x^2+5x`  `(2x+1)^3` | Vectors | `\|(3,4)\|`  `dot (1,2),(3,4)` |
| Integrals | `3x^2+2x`  `3x^2+2x,0,2` (definite) | Mean/median/mode | `2,4,4,5,7` |
| Tangent lines | `x^2-3x,x=2` | Std dev & z | `2,4,4,5,7`  `x=85,mean=70,sd=10` |
| | | Probability | `ncr 10,3`  `binomial n=10,p=0.5,k=3` |

About 20% of the training problems are short word problems (for example
"a 13 ft ladder leans on a wall..."). They work best when worded like the examples.
Ask anything recognizes word problems in other wordings too: on 162 hand-written student-style
questions (`word_test.py`) the right topic is the first guess 87% of the time and in the top 3
98% of the time (it was 58% / 73% before `wordbank.py`).

### How it was built

| Step | File |
|---|---|
| Exact tool evaluator (Python reference) | `calc.py` |
| 27 problem generators, ~80% symbolic / ~20% word | `gen.py` |
| Answers re-checked with SymPy | `verify.py` |
| Tokenizer (256 tokens, BPE that never merges digits) + dataset | `data.py` |
| Model: d=128, 4 layers, 4 heads with one shared K/V head, ReLU MLP 256 | `model.py` |
| Training (1.2M problems, 95M tokens, RTX 3050) | `train.py` |
| Int8 export into AppVars | `export.py` |
| Ask-anything topic classifier (hashed n-grams, linear) + varied wordings | `classify.py`, `wordbank.py` |
| Calculator app: UI, engine, eZ80 MLT kernel, C tool evaluator, grapher, answer check | `ce/src/` |
| 8-bit screen drawing (instead of the graphx library, which would cost 11 KB of RAM) | `ce/src/gfx.c` |
| App text (formulas, help, answer-check rules), packed into the PICOT AppVar | `ce/texts/`, `make_texts.py` |
| PC builds of the same C code, for testing | `host/`, `eval_engine.py`, `test_*.py` |
| PC simulator: the whole app + model, with screenshots | `host/sim/` |

`ckpt/pico_ft.pt` is the model on the calculator: `ckpt/pico.pt` fine-tuned for 6,000 steps after a
training-data fix (unit vectors were written `6/6√2`, which the calculator reads as `(6/6)√2`).
`data/merges.json` is the tokenizer.

#### Rebuild

Needs Python 3.12 with PyTorch, NumPy and SymPy; the [CE C toolchain](https://github.com/CE-Programming/toolchain)
v15 at `C:\CEdev`; MSVC for the PC tests (`host\build.bat`, `host\sim\build.bat`).

```
python data.py 1200000 data 1      # training problems
python data.py 30000 data 2        # validation problems
python train.py --steps 40000      # about 40 min on an RTX 3050
python export.py ckpt/pico_ft.pt out  # int8 AppVars
python classify.py                 # topic classifier -> out/PICOC.8xv
python make_texts.py               # app text -> out/PICOT.8xv and ce/src/texts.h
cd ce && make                      # the calculator app
```

#### Tests (all on the PC)

| Test | Checks | Result |
|---|---|---|
| `verify.py` | generated answers re-solved with SymPy | 0 errors |
| `test_calc_c.py` | C math tool vs Python, 47K real calls + 22K fuzz | identical |
| `eval_engine.py` | the calculator's C engine on fresh problems, plus the answer check on its answers | all right; check: 0 false alarms |
| `test_check.py` | answer check: correct answers pass, answers with one digit changed are caught | 0 false alarms, 9,504 of 9,517 caught |
| `word_test.py` | topic classifier on hand-written word problems | 87% first guess, 98% top 3 |
| `test_examples.py` | every on-screen example | 27/27 |
| `test_classify_c.py` | C classifier vs Python | identical |
| `host/input_test.exe` | every key combination, alpha lock on and off | all pass |
| `test_graph.py` | grapher curves, intersections, windows | all non-word problems in graphable topics plot |
| `host/sim/` | the whole app and model on a PC, screens saved as images | used for every screen in this README |

### Limits

* It is a ~0.5M-parameter model. It is reliable on the problem types it was trained on
  and unreliable on anything else. Odd phrasings and unusual formats can derail it.
* About 0.6M multiply-adds per token on a 48 MHz eZ80, so expect
  roughly 0.5–1.5 seconds per token and 30–90 s for a typical solution.
* Decimal results are shown to 3 places, in single precision.

## PicoLLM Silver for the TI-84 Plus Silver Edition

The same idea squeezed onto a 15 MHz Z80 with 24 KB of RAM and a 96×64 screen: a 220K-parameter
model streamed from archive, the same exact calculator tool, and a plain Flash App (no
jailbreak, no libraries). It is slow: a short quadratic takes about 7 minutes.

| Menu | Typing a problem | Symbol picker (Y=) |
|---|---|---|
| ![PicoLLM Silver menu](docs/screens/silver_menu.png) | ![Typing a problem](docs/screens/silver_edit.png) | ![Symbol picker](docs/screens/silver_symbols.png) |
| **Working** | **Answer** | |
| ![Solving](docs/screens/silver_solving.png) | ![Answer](docs/screens/silver_answer.png) | |

(Rendered from the real app binary running in z88dk-ticks with a model of the TI-OS:
`silver/test/run_hle.ps1`.)

**Install:** download `picollm-silver.zip` from the
[v3.0 release](https://github.com/deeluss/picollm/releases/tag/v3.0), send all seven files with
TI Connect CE (the `.8xv` files to Archive), then **APPS → PicoSlvr**. Details, keys and how it
works: [silver/README.md](silver/README.md).
