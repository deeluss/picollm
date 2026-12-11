"""Set up the TI-OS model run of PicoLLM Silver (silver/test/ti_hle.lua):
boot ROM, the app's pages, and the archived AppVars with real archive headers.

python silver/test/make_hle.py <build dir with p0..p6.bin, p0.map> <out dir> <keys>
keys: space-separated key names (see KEYS) or 'text:...' to type letters/digits."""
import os, re, struct, sys

build, out, keys = sys.argv[1], sys.argv[2], sys.argv[3]
os.makedirs(out, exist_ok=True)
APP0 = 0x69
m = open(os.path.join(build, 'p0.map')).read()
start = int(re.search(r'^start\s+= \$([0-9A-F]{4})', m, re.M).group(1), 16)

rom = bytearray(16384)
boot = bytes([0xF3, 0x31, 0xE0, 0xFF, 0xFD, 0x21, 0xF0, 0x89, 0x3E, APP0, 0xD3, 0x06, 0x3E, 0x81, 0xD3, 0x07,
              0xED, 0x56, 0xFB, 0xC3, start & 255, start >> 8])          # im 1, ei: the OS runs apps with interrupts on
# IM 1 interrupt at $38, like the OS's: complain (port $FE) if bank B is not RAM page 1 or IY is not the flags
isr = [0xF5, 0xDB, 0x07, 0xFE, 0x81, 0x28, 0x02, 0xD3, 0xFE,               # push af; in a,(7); cp 81h; jr z,+2; out (FEh),a
       0xFD, 0xE5, 0xF1, 0xFE, 0x89, 0x28, 0x02, 0xD3, 0xFD,               # push iy; pop af; cp 89h (A = high byte of IY); jr z; out (FDh),a
       0xF1, 0xFB, 0xC9]                                                  # pop af; ei; ret
rom[0x38:0x38 + len(isr)] = bytes(isr)
rom[0:len(boot)] = boot
rom[0x28:0x2B] = bytes([0xC3, 0x00, 0x01])
h = [0xE3, 0xF5, 0x7E, 0xD3, 0xF1, 0x23, 0x7E, 0xD3, 0xF2, 0x23, 0xF1, 0xE3,
     0xD3, 0xF3, 0xF5, 0x7D, 0xD3, 0xF4, 0x7C, 0xD3, 0xF5, 0x7B, 0xD3, 0xF6, 0x7A, 0xD3, 0xF7,
     0x79, 0xD3, 0xF8, 0x78, 0xD3, 0xF9, 0xF1, 0xD3, 0xFA, 0xC3, 0x00, 0x02]
rom[0x100:0x100 + len(h)] = bytes(h)
rom[0x50:0x53] = bytes([0xD3, 0xFF, 0x76])          # bjump(_JForceCmdNoChar): the app quit
open(os.path.join(out, 'rom.bin'), 'wb').write(rom)

for k in range(7):
    b = open(os.path.join(build, f'p{k}.bin'), 'rb').read()
    open(os.path.join(out, f'page{APP0 - k:02x}.bin'), 'wb').write(b.ljust(16384, b'\xff'))

root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
vars_ = [(f'PSIL{i}', open(os.path.join(root, 'out_se', f'psil{i}.bin'), 'rb').read()) for i in range(5)]
vars_.append(('PICOC', open(os.path.join(root, 'out', 'PICOC.8xv'), 'rb').read()[74:-2]))
arch = bytearray(b'\xff' * 0x10)
table = []
for name, data in vars_:
    off = len(arch)
    page, addr = 0x20 + off // 16384, 0x4000 + off % 16384
    nb = name.encode()
    body = bytes([0x15, 0, 0]) + struct.pack('<H', addr) + bytes([page, len(nb)]) + nb + struct.pack('<H', len(data)) + data
    arch += b'\xfc' + struct.pack('<H', len(body)) + body
    table.append(f'{name} {page} {addr}')
arch += b'\xff' * (-len(arch) % 16384)
for i in range(len(arch) // 16384):
    open(os.path.join(out, f'page{0x20 + i:02x}.bin'), 'wb').write(arch[i * 16384:(i + 1) * 16384])
open(os.path.join(out, 'vars.txt'), 'w').write('\n'.join(table) + '\n')

KEYS = dict(Down=1, Left=2, Right=3, Up=4, Enter=9, Add=10, Sub=11, Mul=12, Div=13, Power=14, Clear=15,
            Chs=17, RParen=21, LParen=29, Comma=37, Store=42, Square=45, Alpha=48, Second=54, Del=56, Math=47,
            GraphVar=40, DecPnt=25, Yequ=53, Graph=49)
DIG = {'0': 33, '1': 34, '2': 26, '3': 18, '4': 35, '5': 27, '6': 19, '7': 36, '8': 28, '9': 20}
codes = []
for tok in keys.split():
    if tok.startswith('num:'):
        codes += [DIG[c] for c in tok[4:]]
    else:
        codes.append(KEYS[tok] if tok in KEYS else DIG[tok])
open(os.path.join(out, 'keys.bin'), 'wb').write(bytes(codes))
print(f'start {start:04X}, {len(codes)} keys, archive {len(arch)} bytes:', table)
