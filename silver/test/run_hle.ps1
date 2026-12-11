# Run the built PicoLLM Silver app (silver\build.ps1 first) in z88dk-ticks with the
# TI-OS model.  usage: run_hle.ps1 "<keys>" [-Counter n]   (screens: silver\test\hle\*.png)
param([string]$Keys = "Clear", [long]$Counter = 20000000000)
$z = if ($env:Z88DK) { $env:Z88DK } else { "$env:TEMP\z88" }
$env:PATH = "$z\bin;$env:PATH"; $env:ZCCCFG = "$z\lib\config"
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$out = "$root\silver\test\hle"
Remove-Item -Recurse -Force $out -ErrorAction SilentlyContinue
python "$root\silver\test\make_hle.py" "$env:TEMP\pico_silver_build" $out $Keys
$env:HLE_DIR = $out
Copy-Item "$root\silver\test\ti_hle.lua" $out
Set-Location $out
cmd /c "z88dk-ticks -b lua -lua ti_hle.lua -int 100000 -counter $Counter rom.bin > ticks.txt 2> log.txt"
python -c "import glob,sys`nfrom PIL import Image`nfor f in sorted(glob.glob('screen_*.pgm')): Image.open(f).resize((384,256),Image.NEAREST).save(f[:-4]+'.png')"
Get-Content log.txt | Select-Object -Last 40
