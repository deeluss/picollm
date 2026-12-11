-- A small TI-84 Plus Silver Edition + TI-OS model for z88dk-ticks, enough to run the
-- PicoLLM Silver Flash App: ROM page 0 (boot code and a bcall handler from make_hle.py),
-- bank A = flash page from port 6, bank B = flash page or RAM page 1 from port 7,
-- RAM at $8000-$FFFF.  bcalls report their number and registers on ports $F1-$FA and
-- this file answers by serving a short "ld a/bc/de/hl, scf/ccf, ret" block at $0200.
-- Keys come from HLE_DIR/keys.bin: a key is handed to the second GetCSC in a row (the
-- app's wait loop), each time saving the screen as HLE_DIR/screen_NN.pgm.
local dir = os.getenv("HLE_DIR") or "."
local function readfile(p) local f = io.open(p, "rb"); if not f then return nil end local s = f:read("a"); f:close(); return s end
local rom = readfile(dir .. "/rom.bin")
local flash = {}
for p = 0, 127 do flash[p] = readfile(string.format("%s/page%02x.bin", dir, p)) end
local ram = {}
math.randomseed(tonumber(os.getenv("HLE_SEED") or "7"))
for i = 0, 0x7fff do ram[i] = math.random(0, 255) end   -- like real RAM: leftovers, not zeros
local port6, port7 = 0x69, 0x81
local vars = {}
for line in io.lines(dir .. "/vars.txt") do
    local n, p, a = line:match("^(%S+) (%d+) (%d+)")
    if n then vars[n] = { tonumber(p), tonumber(a) } end
end
local keys = readfile(dir .. "/keys.bin") or ""
local ki, polls, shots, lcd_copies = 1, 0, 0, 0
local resp = {}
local id, R = 0, {}

local function fb(page, off)
    local s = flash[page]
    if not s then return 0xff end
    return s:byte(off + 1) or 0xff
end

local function shot(tag)
    shots = shots + 1
    local f = io.open(string.format("%s/screen_%02d.pgm", dir, shots), "wb")
    f:write("P5 96 64 255\n")
    local t = {}
    for y = 0, 63 do
        for x = 0, 95 do
            local b = ram[0x9340 - 0x8000 + y * 12 + (x >> 3)]
            t[#t + 1] = string.char(((b >> (7 - (x & 7))) & 1) == 1 and 0 or 255)
        end
    end
    f:write(table.concat(t))
    f:close()
    io.stderr:write(string.format("screen %d (%s)\n", shots, tag))
end

local nread, prof = 0, {}
local function dump_prof()
    local t = {}
    for k, v in pairs(prof) do t[#t + 1] = { k, v } end
    table.sort(t, function(a, b) return a[2] > b[2] end)
    local f = io.open(dir .. "/profile.txt", "w")
    for i = 1, math.min(60, #t) do f:write(string.format("%s %d\n", t[i][1], t[i][2])) end
    f:close()
end
function memory_read(addr, _type, cycles)
    addr = addr & 0xffff
    nread = nread + 1
    if nread % 1009 == 0 then
        local key
        if addr < 0x4000 then key = string.format("rom:%04X", addr & 0xFFF0)
        elseif addr < 0x8000 then key = string.format("p%02X:%04X", port6, addr & 0xFFF0)
        else key = string.format("ram:%04X", addr & 0xFF00) end
        prof[key] = (prof[key] or 0) + 1
        if nread % (1009 * 200000) == 0 then dump_prof() end
    end
    if addr < 0x4000 then
        if addr >= 0x200 and addr < 0x200 + #resp then return resp[addr - 0x200 + 1] end
        return rom:byte(addr + 1) or 0
    elseif addr < 0x8000 then
        return fb(port6, addr - 0x4000)
    elseif addr < 0xC000 and (port7 & 0x80) == 0 then
        return fb(port7, addr - 0x8000)
    end
    return ram[addr - 0x8000]
end

function memory_write(addr, value, _type, cycles)
    addr = addr & 0xffff
    if addr < 0x4000 and cycles == 0 then return 0 end
    if addr < 0x8000 or (addr < 0xC000 and (port7 & 0x80) == 0) then
        io.stderr:write(string.format("write to ROM/flash %04X (port6 %02X port7 %02X)\n", addr, port6, port7))
        return 0
    end
    ram[addr - 0x8000] = value & 0xff
    return 0
end

local function respond(a, bc, de, hl, carry)
    -- the real OS calls are documented "destroys all": wipe IX too (ld ix,$A5A5)
    local r = { 0xDD, 0x21, 0xA5, 0xA5, 0x3E, a & 0xff, 0x01, bc & 0xff, (bc >> 8) & 0xff, 0x11, de & 0xff, (de >> 8) & 0xff,
                0x21, hl & 0xff, (hl >> 8) & 0xff, 0x37 }
    if not carry then r[#r + 1] = 0x3F end
    r[#r + 1] = 0xC9
    resp = r
end

local names = { [0x4018] = "GetCSC", [0x486A] = "GrBufCpy", [0x42E5] = "MemChk", [0x42FD] = "EnoughMem",
                [0x42F7] = "InsertMem", [0x4357] = "DelMem", [0x42F1] = "ChkFindSym", [0x508F] = "ForceFullScreen",
                [0x4540] = "ClrLCDFull" }

local function bcall()
    local a, bc, de, hl = R.a, R.c | (R.b << 8), R.e | (R.d << 8), R.l | (R.h << 8)
    if id == 0x4018 then
        polls = polls + 1
        local k = 0
        if polls >= 2 then
            if ki <= #keys then
                shot("key " .. keys:byte(ki))
                k = keys:byte(ki); ki = ki + 1; polls = 0
            else
                shot("end of keys")
                os.exit(0)
            end
        end
        respond(k, bc, de, hl, false)
        return
    end
    polls = 0
    if id == 0x486A then
        lcd_copies = lcd_copies + 1
        if lcd_copies % 25 == 0 then shot("lcd " .. lcd_copies .. " at " .. R.cyc) end
        respond(a, bc, de, hl, false)
    elseif id == 0x42E5 then respond(a, bc, de, 24000, false)
    elseif id == 0x42FD then respond(a, bc, de, hl, hl > 24000)
    elseif id == 0x42F7 or id == 0x4357 or id == 0x508F or id == 0x4540 then respond(a, bc, de, hl, false)
    elseif id == 0x42F1 then
        local n = {}
        for i = 1, 8 do local c = ram[0x8478 - 0x8000 + i]; if c == 0 then break end n[#n + 1] = string.char(c) end
        local v = vars[table.concat(n)]
        if v and ram[0x8478 - 0x8000] == 0x15 then
            respond(a, v[1] << 8, v[2], hl, false)
        else
            io.stderr:write("ChkFindSym: no " .. table.concat(n) .. "\n")
            respond(a, bc, de, hl, true)
        end
    else
        io.stderr:write(string.format("unknown bcall %04X\n", id))
        respond(a, bc, de, hl, false)
    end
end

function io_in(addr, st)
    local p = addr & 0xff
    if p == 6 then return port6 end
    if p == 7 then return port7 end
    return 0xff
end

function io_out(addr, value, st)
    local p, v = addr & 0xff, value & 0xff
    if p == 6 then port6 = v; return 0 end
    if p == 7 then port7 = v; return 0 end
    if p == 0x20 then return 0 end
    if p == 0xF1 then id = v; return 0 end
    if p == 0xF2 then id = id | (v << 8); return 0 end
    if p == 0xF3 then R.a = v; return 0 end
    if p == 0xF4 then R.l = v; return 0 end
    if p == 0xF5 then R.h = v; return 0 end
    if p == 0xF6 then R.e = v; return 0 end
    if p == 0xF7 then R.d = v; return 0 end
    if p == 0xF8 then R.c = v; return 0 end
    if p == 0xF9 then R.b = v; return 0 end
    if p == 0xFA then R.cyc = st; bcall(); return 0 end
    if p == 0xFE then io.stderr:write(string.format("INTERRUPT WITH BANK B = %02X\n", v)); return 0 end
    if p == 0xFD then io.stderr:write(string.format("INTERRUPT WITH IY HIGH = %02X\n", v)); return 0 end
    if p == 0xFF then shot("app quit"); io.stderr:write("app quit\n"); os.exit(0) end
    io.stderr:write(string.format("out %02X <- %02X\n", p, v))
    return 0
end

function memory_mmu_text() return string.format("p6=%02X p7=%02X", port6, port7) end
