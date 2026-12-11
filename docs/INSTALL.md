# Install picoLLM on a TI-84 Plus CE: beginner guide

This takes about 10 minutes the first time. You need a computer (Windows or Mac), the
calculator, and the USB cable that came with it (the charging cable).

## What you need

| # | What | Why | Link | Cost |
|---|---|---|---|---|
| 1 | **TI-84 Plus CE** or **TI-84 Plus CE Python** | picoLLM runs on it | – | – |
| 2 | **TI Connect CE** | sends files from the computer to the calculator | [education.ti.com](https://education.ti.com/en/products/computer-software/ti-connect-ce-sw) | free |
| 3 | **picoLLM** (one zip with all 14 files) | the app and the model | [⬇ picollm-calculator.zip](https://github.com/deeluss/picollm/releases/latest/download/picollm-calculator.zip) | free |
| 4 | **arTIfiCE** (only on OS 5.5 or newer) | TI blocks C programs on newer OS versions; this turns them back on | [arTIfiCE page](https://yvantt.github.io/arTIfiCE/) · [downloads](https://github.com/YvanTT/arTIfiCE/releases) | free |
| 5 | *Optional:* **Cesium** | a nicer program launcher | [⬇ cesium.zip](https://github.com/mateoconlechuga/cesium/releases/latest/download/cesium.zip) | free |

## 1. Check your calculator's OS version

On the calculator press `2nd` `+` (MEM), then **1: About**. The version is the number like
`5.8.4`. Write it down; it decides step 5.

## 2. Install TI Connect CE

Download it from the link above (choose Windows or Mac), run the installer, and open it.
Plug the calculator in. It shows up under **Connected calculators** on the left.

## 3. Download and unzip picoLLM

Download **picollm-calculator.zip** and unzip it (Windows: right-click → *Extract All*).
You get these 14 files:

| File | What it is |
|---|---|
| `PICOLLM.8xp` | the program you run (a small launcher) |
| `PICOLLM0.8xv`, `PICOLLM1.8xv` | the app itself (106 KB) |
| `PICOT.8xv` | the app's text: formulas, help, answer-check rules |
| `PICOC.8xv` | the Ask-anything topic guesser |
| `PICOM.8xv`, `PICOW0.8xv` … `PICOW7.8xv` | the model (about 500 KB) |

picoLLM does **not** need the CE C libraries (`clibs.8xg`), which many other calculator programs
use. It draws the screen with its own code to save RAM.

## 4. Send the files to the calculator

1. On the calculator, go to the home screen (press `2nd` `mode` (QUIT) until you see the
   blinking cursor). TI Connect cannot send while a program is running.
2. In TI Connect CE, click the **Calculator Explorer** icon (second icon on the far left).
3. Drag **all 14 picoLLM files** into the window, or use the
   **Send to calculators** button (top left) and pick them.
4. In the dialog, set **Location** to **Archive** for every file, and keep
   **Replace existing content** checked.
5. Click **SEND**. It takes a minute or two (the model is about 500 KB).

Archive is the calculator's long-term storage. Files there are safe from RAM resets and
take no RAM.

## 5. Turn on C programs (OS 5.5 and newer only)

If your OS (step 1) is **5.4 or older**, skip this step.

Otherwise TI blocks programs like picoLLM, and you need **arTIfiCE**. Which version depends on
your OS:

* **OS 5.8.5:** arTIfiCE **v3** (`arTIfiCE_v3_CE.zip`). It uses the Inequalz app and a RAM
  reset; follow the steps on the [arTIfiCE page](https://yvantt.github.io/arTIfiCE/) exactly.
  After it is set up, programs run from the normal `prgm` menu.
* **OS 5.5 to 5.8.4:** arTIfiCE **v2.1** (`arTIfiCE_v2.1.8xp`, on the
  [downloads page](https://github.com/YvanTT/arTIfiCE/releases)). The
  [arTIfiCE page](https://yvantt.github.io/arTIfiCE/) explains how to start it from the `prgm`
  menu; it then lists your programs, including PICOLLM.

Read the arTIfiCE page before you start, and back up anything important first.

## 6. Run picoLLM

* With arTIfiCE v2.1 or Cesium: pick **PICOLLM** from its list.
* With arTIfiCE v3, or on OS 5.4 and older: press `prgm`, choose **PICOLLM**, press `enter`
  (on older OS versions the home screen shows `Asm(prgmPICOLLM)`; press `enter` again).

You should see the picoLLM logo, then the home menu. Try **Ask anything** →
`derivative of 3x^4` → **SEND** (the `y=` key).

## If it says ERR:MEMORY

picoLLM loads its 106 KB app into RAM while it runs, so it needs about **108 KB of free RAM**.
To see how much you have: `2nd` `+` (MEM) → **2: Mem Management/Delete…**. The top line
shows *RAM FREE*.

To free RAM without deleting anything, move other programs to Archive:

1. `2nd` `+` (MEM) → **2: Mem Management/Delete…** → **1: All…**
2. Arrow to a program or AppVar that has **no `*`** in front of it (it is in RAM).
3. Press `enter`. A `*` appears, so it is now archived and uses no RAM.
4. Repeat for big items (games are often 10–20 KB), then `clear` and try again.

Nothing is deleted. To use an archived program in RAM again later, do the same steps and press
`enter` on it again to remove the `*`.

## Other problems

| You see | Fix |
|---|---|
| **Model not found … PICOM PICOW0-7 PICOC PICOT** | One of those files is missing or was sent to RAM and lost. Send it again, to Archive. |
| **PICOC not found** (Ask anything) | Send `PICOC.8xv` again. |
| **ERR:INVALID**, or nothing happens on OS 5.5+ | arTIfiCE is not active. Redo step 5 (after a RAM reset, launch it again). |
| TI Connect says **Calculator is busy** | Quit the program on the calculator (`2nd` `mode`), then send again. |

## Updating to a new version

Download the new zip and send all its files again with **Replace existing content** checked.
Your Alpha-lock setting (`PICOSET`) is kept.

## First steps

* **Ask anything:** type a question your own way, even a word problem. picoLLM shows its top 3
  guesses for the topic; press SOLVE.
* **Topics:** pick a group, then a topic, then press **EXAMPLE** to see the input format.
* **Answer:** under the answer, ✓ **checked** means picoLLM tested it a second way (for example
  by putting the solution back into the equation).
* **STEPS** (`trace` key): the solution one line at a time. **GRAPH** (`graph` key): a plot.
* **Formula sheet:** the last item on the home screen.
* **HELP** (`window` key on the home screen): every key; page 6 shows which key types each letter.

## TI-84 Plus Silver Edition (PicoLLM Silver)

The Silver Edition can't run the CE app. It has its own version, PicoLLM Silver:

1. Install TI Connect CE (step 2 above) and connect the calculator.
2. From the release, take the files in `silver/`: `PicoSlvr.8xk`, `PSIL0.8xv` … `PSIL4.8xv` and
   `PICOC.8xv`.
3. Drag them onto the calculator in TI Connect CE's Calculator Explorer. Send the `.8xv` files to
   **Archive**.
4. On the calculator press **APPS** and choose **PicoSlvr**.

It needs about 23 KB of free RAM while it runs and takes several minutes per problem.
More in [silver/README.md](../silver/README.md).
