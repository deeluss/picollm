# Build PicoLLM Silver (TI-84 Plus Silver Edition Flash App) with z88dk.
#   powershell -ExecutionPolicy Bypass -File silver\build.ps1
# z88dk unpacked at $env:Z88DK (default %TEMP%\z88: it must sit on a short path).
# Output: silver\bin\PicoSlvr.8xk
$ErrorActionPreference = "Continue"
$z = if ($env:Z88DK) { $env:Z88DK } else { "$env:TEMP\z88" }
$env:PATH = "$z\bin;$env:PATH"; $env:ZCCCFG = "$z\lib\config"
$root = (Resolve-Path "$PSScriptRoot\..").Path
$src = "$root\silver\src"
$w = "$env:TEMP\pico_silver_build"
Remove-Item -Recurse -Force $w -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $w | Out-Null
Copy-Item "$src\*" $w
Copy-Item "$root\ce\src\calc.c", "$root\ce\src\calc.h", "$root\ce\src\charset.h", "$root\ce\src\input.c", "$root\ce\src\input.h", "$root\ce\src\keys.h", "$root\ce\texts\strip_phrases.inc" $w
Set-Location $w

$CC = @("-compiler=sdcc", "--reserve-regs-iy", "-SO3", "--opt-code-size", "--math32", "-I$w")
$MEM = 0x9D95
$STACK = 1024

function Run([string]$what, [scriptblock]$cmd) {
    $out = & $cmd 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0 -or $out -match "error:|error \d") { Write-Host $out; throw "$what failed" }
}

# 1. the far-call trampoline, assembled at its RAM address
Run "tramp" { z88dk-z80asm -b tramp.asm }

# 2. the engine's memory layout on the Z80
Run "probe" { zcc +test @CC "-DSE_MEM_ADDR=$MEM" probe.c -o probe.bin }
$lay = @{}
(cmd /c "z88dk-ticks probe.bin") | ForEach-Object { if ($_ -match "^(\w+)=(\d+)") { $lay[$matches[1]] = [int]$matches[2] } }
if ($MEM + $lay.qtab -ne 0xC000) { throw "square table not at C000 ($($MEM + $lay.qtab))" }
if ($MEM + $lay.a8 -lt 0xC000) { throw "kernel buffers below C000" }
$block = $lay.size + $STACK
$calcRam = $MEM + $lay.calc
"engine RAM {0} bytes + stack {1} = {2} bytes at 9D95-{3:X4}; calculator RAM at {4:X4}" -f $lay.size, $STACK, $block, ($MEM + $block), $calcRam

# 3. pages: sources, RAM for globals, functions other pages call, functions it calls elsewhere
$pages = @(
    @{ name = "p0"; first = $true; bss = 0x9872; defs = @("-DSE_BLOCK=$block")
       src = @("ui_se.c", "input.c", "ka.c", "os_se.asm", "far0.asm")
       exports = @("_se_emit") },
    @{ name = "p1"; bss = 0x8A3A; defs = @("-DSE_MEM_ADDR=$MEM")
       src = @("engine_se.c", "se_z80.c", "arch.c", "kern.asm", "flread.asm", "os_se.asm")
       exports = @("_se_init", "_se_generate", "_se_char_ok", "_se_platform_init", "_se_find_model", "_se_calc_ram") },
    @{ name = "p2"; bss = $calcRam; defs = @("-DCALC_PAGE=1", "-DMAXL=16")
       src = @("calc.c", "calc_tool.c", "z80helpers.c", "pjmp.asm"); exports = @("_se_tool", "_expr", "_fmt") },
    @{ name = "p3"; bss = $calcRam; defs = @("-DCALC_PAGE=2", "-DMAXL=16")
       src = @("calc.c", "z80helpers.c", "pjmp.asm")
       exports = @("_flv", "_ex", "_mk", "_rmul", "_add", "_mul", "_divv", "_vsqrt", "_vpow", "_need_int") },
    @{ name = "p4"; bss = $calcRam; defs = @("-DCALC_PAGE=3", "-DMAXL=16")
       src = @("calc.c", "z80helpers.c", "pjmp.asm"); exports = @("_call") },
    @{ name = "p5"; bss = $calcRam; defs = @("-DCALC_PAGE=4", "-DMAXL=16")
       src = @("calc.c", "z80helpers.c", "pjmp.asm"); exports = @("_listfn", "_vlog") },
    @{ name = "p6"; bss = 0x9A40; defs = @()
       src = @("cls_se.c", "arch.c", "ka.c", "flread.asm", "os_se.asm"); exports = @("_cls_init", "_cls_top3", "_cls_strip") }
)
$needs = @{
    p0 = $pages[1].exports + $pages[6].exports; p1 = @("_se_emit", "_se_tool"); p2 = $pages[3].exports + @("_call")
    p3 = @(); p4 = $pages[3].exports + @("_listfn", "_vlog"); p5 = $pages[3].exports + @("_fmt"); p6 = @()
}
$where = @{}
for ($i = 0; $i -lt $pages.Count; $i++) { foreach ($e in $pages[$i].exports) { $where[$e] = $i } }

function Write-Stubs($p, $addr) {
    $lines = @("; far-call stubs (silver/build.ps1)", "    SECTION code_compiler")
    foreach ($s in $needs[$p.name]) {
        $a = if ($addr.ContainsKey($s)) { $addr[$s] } else { 0 }
        $lines += "    PUBLIC $s", "${s}:", "    ld a,$($where[$s])", ("    ld hl,0x{0:X4}" -f $a), "    jp 0xBF58"
    }
    Set-Content -Encoding ascii "stubs_$($p.name).asm" $lines
}

function Build-Page($p) {
    $sub = if ($p.first) { @("-startup=0", "-pragma-define:MULTI_PAGE_CALLS=1") } else { @("-startup=9") }
    $zargs = @("+ti83p") + $CC + $p.defs + $sub + @("-subtype=none", "-crt0=$w\crt_app.asm", ("-pragma-define:PAGE_BSS=0x{0:X4}" -f $p.bss), "-m") + $p.src + @("stubs_$($p.name).asm", "-o", "$($p.name).bin")
    $out = & zcc @zargs 2>&1 | Out-String
    if (-not (Test-Path "$($p.name).bin") -or $out -match "error:|error \d") { Write-Host $out; throw "page $($p.name) failed" }
}

function Read-Map($name) {
    $m = @{}
    Get-Content "$name.map" | ForEach-Object { if ($_ -match '^(\S+)\s+= \$([0-9A-F]{4}) ; addr, public') { $m[$matches[1]] = [Convert]::ToInt32($matches[2], 16) } }
    return $m
}

$addr = @{}
foreach ($pass in 1, 2) {
    foreach ($p in $pages) { Write-Stubs $p $addr; Build-Page $p }
    $maps = @{}
    foreach ($p in $pages) { $maps[$p.name] = Read-Map $p.name }
    foreach ($p in $pages) { foreach ($e in $p.exports) { $addr[$e] = $maps[$p.name][$e] } }
}

# 4. checks: page sizes, shared calculator globals at the same addresses on every calculator page
$over = $false
foreach ($p in $pages) {
    $len = (Get-Item "$($p.name).bin").Length
    "{0}: {1,6} bytes" -f $p.name, $len
    if ($len -gt 16384) { $over = $true }
}
if ($over) { throw "a page is over 16 KB" }
$m0 = Get-Content p0.map | Select-String '^__bss_compiler_(head|size)\s+= \$([0-9A-F]{4})' | ForEach-Object { [Convert]::ToInt32($_.Matches[0].Groups[2].Value, 16) }
"first page variables {0:X4}-{1:X4}" -f $m0[0], ($m0[0] + $m0[1])
if ($m0[0] + $m0[1] -gt 0x9A40) { throw "first page variables run into the classifier page's" }
$m6 = Get-Content p6.map | Select-String '^__bss_compiler_(head|size)\s+= \$([0-9A-F]{4})' | ForEach-Object { [Convert]::ToInt32($_.Matches[0].Groups[2].Value, 16) }
"classifier page variables {0:X4}-{1:X4}" -f $m6[0], ($m6[0] + $m6[1])
if ($m6[0] + $m6[1] -gt 0x9B72) { throw "classifier variables run past appBackupScreen" }
$shared = @("_undef_jb", "_text_res", "_S", "_I", "_Lst", "_nL", "_pool", "_pool_top", "_ys", "_cnt")
$calcMaps = @("p2", "p3", "p4", "p5") | ForEach-Object {
    $m = @{}
    Get-Content "$_.map" | ForEach-Object { if ($_ -match '^(_\w+)\s+= \$([0-9A-F]{4}) ; addr, local, , calc_c, bss') { $m[$matches[1]] = $matches[2] } }
    , $m
}
foreach ($s in $shared) {
    $vals = $calcMaps | ForEach-Object { $_[$s] } | Where-Object { $_ } | Select-Object -Unique
    if (@($vals).Count -gt 1) { throw "calculator variable $s differs between pages: $vals" }
}
$top = 0
foreach ($cm in $calcMaps) { foreach ($v in $cm.Values) { $top = [Math]::Max($top, [Convert]::ToInt32($v, 16)) } }
"calculator globals end near {0:X4} (room until {1:X4})" -f $top, ($calcRam + 3072)

# 5. the signed app
Run "appmake" { z88dk-appmake +ti83papp --combine-pages --output PicoSlvr.8xk --other-pages p0.bin,p1.bin,p2.bin,p3.bin,p4.bin,p5.bin,p6.bin }
New-Item -ItemType Directory -Force "$root\silver\bin" | Out-Null
Copy-Item PicoSlvr.8xk "$root\silver\bin\" -Force
"wrote silver\bin\PicoSlvr.8xk ({0} bytes)" -f (Get-Item PicoSlvr.8xk).Length
