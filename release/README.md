# picoLLM calculator files

Send **all 14 files** in this folder (except `logo_preview.png`) to the calculator's **Archive**
with TI Connect CE. (picoLLM does not need the CE C libraries.)

* New to this? Read the step-by-step guide: [docs/INSTALL.md](../docs/INSTALL.md)
* Or download everything as one zip:
  https://github.com/deeluss/picollm/releases/latest/download/picollm-calculator.zip

| File | What it is |
|---|---|
| `PICOLLM.8xp` | the program you run |
| `PICOLLM0.8xv`, `PICOLLM1.8xv` | the app (106 KB, loaded into RAM while it runs) |
| `PICOT.8xv` | the app's text: formulas, help, answer-check rules |
| `PICOC.8xv` | the Ask-anything topic guesser |
| `PICOM.8xv`, `PICOW0.8xv` … `PICOW7.8xv` | the model |

picoLLM needs about **108 KB of free RAM** while it runs.
