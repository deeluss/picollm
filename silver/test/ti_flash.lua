-- TI-84 Plus Silver Edition memory banking for z88dk-ticks, enough for the PicoLLM Silver
-- engine test: 64 KB of RAM, and port 7 mapping a flash page at $8000-$BFFF when its top
-- bit is clear.  The model AppVars (SE_DIR/psil<n>.bin) sit in "archive" from page
-- $10 + 5n at offset $123 * (n + 1), as silver/test/ttest.c expects.
-- Ports: $11 in = the problem (topic, then prompt bytes, 0); $12 out = a tool call's
-- expression (0 ends it); $10 in = the recorded result (0 ends it).
-- Environment: SE_DIR, SE_PROBLEM (file: topic byte, prompt), SE_TOOLS (file: lines expr TAB result).
local ram = {}
for i = 1, 65536 do ram[i] = 0 end
local flash = {}
local port7 = 0x81

local dir = os.getenv("SE_DIR") or "."
for n = 0, 7 do
    local f = io.open(dir .. "/psil" .. n .. ".bin", "rb")
    if f then
        local data = f:read("a")
        f:close()
        local page, off = 0x10 + 5 * n, 0x123 * (n + 1)
        for i = 1, #data do
            local p = flash[page]
            if not p then p = {}; flash[page] = p end
            p[off] = data:byte(i)
            off = off + 1
            if off == 0x4000 then off = 0; page = page + 1 end
        end
    end
end

local problem = {}
do
    local f = assert(io.open(os.getenv("SE_PROBLEM"), "rb"))
    local s = f:read("a")
    f:close()
    for i = 1, #s do problem[#problem + 1] = s:byte(i) end
    problem[#problem + 1] = 0
end
local tools = {}
do
    local f = io.open(os.getenv("SE_TOOLS") or "", "rb")
    if f then
        for line in f:lines() do
            local e, r = line:match("^(.-)\t(.*)$")
            if e then tools[#tools + 1] = { e, r } end
        end
        f:close()
    end
end
local pi, ti, expr, res, ri = 1, 0, {}, "", 1
local mark0 = 0

function memory_read(addr, _type, cycles)
    addr = addr & 0xffff
    if addr >= 0x8000 and addr < 0xC000 and (port7 & 0x80) == 0 then
        local p = flash[port7]
        return (p and p[addr - 0x8000]) or 0xff
    end
    return ram[addr + 1]
end

function memory_write(addr, value, _type, cycles)
    addr = addr & 0xffff
    if addr >= 0x8000 and addr < 0xC000 and (port7 & 0x80) == 0 then
        io.stderr:write(string.format("write to flash at %04X\n", addr))
        return 0
    end
    ram[addr + 1] = value & 0xff
    return 0
end

function io_in(addr, st)
    local p = addr & 0xff
    if p == 7 then return port7 end
    if p == 0x11 then
        local v = problem[pi] or 0
        pi = pi + 1
        return v
    end
    if p == 0x10 then
        local v = 0
        if ri <= #res then v = res:byte(ri) end
        ri = ri + 1
        return v
    end
    return 0xff
end

function io_out(addr, value, st)
    local p = addr & 0xff
    if p == 7 then port7 = value & 0xff; return 0 end
    if p == 0x13 then
        if value == 1 then mark0 = st else io.stderr:write(string.format("BENCH %d cycles\n", st - mark0)) end
        return 0
    end
    if p == 0x12 then
        if value ~= 0 then
            expr[#expr + 1] = string.char(value)
        else
            local e = table.concat(expr)
            expr = {}
            ti = ti + 1
            local want = tools[ti]
            if want and want[1] == e then
                res = want[2]
            else
                io.stderr:write("TOOL MISMATCH: " .. e .. " (expected " .. (want and want[1] or "none") .. ")\n")
                res = want and want[2] or ""
            end
            ri = 1
        end
        return 0
    end
    return -1
end

function memory_mmu_text()
    return string.format("port7=%02X", port7)
end
