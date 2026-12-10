@echo off
rem Build the picoLLM PC simulator (the real app + model, screens saved as BMP).
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
set S=..\..\ce\src
set F=/nologo /O2 /W3 /fp:strict /wd4244 /wd4267 /D_CRT_SECURE_NO_WARNINGS /DPICO_HOST /Iinclude /I%S%
cl %F% /c /Dmain=pico_main %S%\main.c %S%\ui.c %S%\help.c %S%\graph.c %S%\gspec.c %S%\engine.c %S%\calc.c %S%\input.c %S%\classify.c %S%\check.c %S%\formulas.c %S%\steps.c %S%\texts.c %S%\gfx.c || exit /b 1
cl %F% sim.c main.obj ui.obj help.obj graph.obj gspec.obj engine.obj calc.obj input.obj classify.obj check.obj formulas.obj steps.obj texts.obj gfx.obj /Fe:sim.exe || exit /b 1
del *.obj 2>nul
