# Build silver/test/ttest.c for the Z80 and run it in z88dk-ticks with the TI flash model.
# usage: run_ticks.ps1 [-Dbg] [-Counter n]   (z88dk unpacked at $env:Z88DK or %TEMP%\z88)
param([switch]$Dbg, [switch]$Tok, [string]$Main = "ttest.c", [string]$Problem = "", [switch]$NoEngine, [long]$Counter = 4000000000)
$z = if ($env:Z88DK) { $env:Z88DK } else { "$env:TEMP\z88" }
$env:PATH = "$z\bin;$env:PATH"; $env:ZCCCFG = "$z\lib\config"
$root = Resolve-Path "$PSScriptRoot\..\.."
$w = "$env:TEMP\pico_ticks"
New-Item -ItemType Directory -Force $w | Out-Null
Copy-Item "$root\silver\src\*", "$root\silver\test\$Main", "$root\silver\test\ti_flash.lua" $w -Force
Set-Location $w
Remove-Item ttest.bin -ErrorAction SilentlyContinue
$defs = @("-DSE_MEM_ADDR=0x9D95")
if ($Dbg) { $defs += "-DSE_DEBUG" }
if ($Tok) { $defs += "-DSE_TOKTEST" }
zcc +test -compiler=sdcc --reserve-regs-iy -SO3 --opt-code-size --math32 @defs $Main $(if (-not $NoEngine) { "engine_se.c" }) se_z80.c kern.asm flread.asm arch.c os_se.asm -o ttest.bin -m 2>&1 | Where-Object { $_ -match "rror" }
$env:SE_DIR = "$root\out_se"; $env:SE_PROBLEM = if ($Problem) { $Problem } else { "$root\silver\test\problem.bin" }; $env:SE_TOOLS = "$root\silver\test\tools.txt"
cmd /c "z88dk-ticks -b lua -lua ti_flash.lua -counter $Counter ttest.bin > out.bin 2> err.txt"
Copy-Item out.bin, err.txt "$root\silver\test\" -Force
