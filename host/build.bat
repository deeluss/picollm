@echo off
rem Build the host test programs with MSVC (x64).
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
cl /nologo /O2 /W3 /fp:strict /D_CRT_SECURE_NO_WARNINGS calc_driver.c ..\ce\src\calc.c /Fe:calc_driver.exe || exit /b 1
if exist engine_driver.c cl /nologo /O2 /W3 /fp:strict /D_CRT_SECURE_NO_WARNINGS engine_driver.c ..\ce\src\engine.c ..\ce\src\calc.c /Fe:engine_driver.exe || exit /b 1
del *.obj 2>nul
cl /nologo /O2 /W3 /fp:strict /D_CRT_SECURE_NO_WARNINGS gspec_driver.c ..\ce\src\gspec.c ..\ce\src\calc.c ..\ce\src\texts.c /Fe:gspec_driver.exe || exit /b 1
del *.obj 2>nul
cl /nologo /O2 /W3 /D_CRT_SECURE_NO_WARNINGS input_test.c ..\ce\src\input.c /Fe:input_test.exe || exit /b 1
del *.obj 2>nul
cl /nologo /O2 /W3 /fp:strict /D_CRT_SECURE_NO_WARNINGS classify_driver.c ..\ce\src\classify.c ..\ce\src\texts.c /Fe:classify_driver.exe || exit /b 1
del *.obj 2>nul
cl /nologo /O2 /W3 /fp:strict /D_CRT_SECURE_NO_WARNINGS check_driver.c ..\ce\src\check.c ..\ce\src\gspec.c ..\ce\src\calc.c ..\ce\src\texts.c /Fe:check_driver.exe || exit /b 1
del *.obj 2>nul
if exist engine_se_driver.c cl /nologo /O2 /W3 /fp:strict /D_CRT_SECURE_NO_WARNINGS engine_se_driver.c ..\silver\src\engine_se.c ..\ce\src\calc.c /Fe:engine_se_driver.exe || exit /b 1
