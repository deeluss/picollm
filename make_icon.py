"""Draw the picoLLM wordmark as PNGs: a 16x16 program icon and a large preview.

Style: pale LCD blue with navy ink; "pico" regular, "LLM" bold, then a cursor.
"""
import struct
import sys
import zlib

LCD = (207, 232, 243)
INK = (11, 22, 34)

G = {
    'p': [".....", ".....", "####.", "#...#", "#...#", "####.", "#....", "#...."],
    'i': ["..#..", ".....", ".##..", "..#..", "..#..", "..#..", ".###.", "....."],
    'c': [".....", ".....", ".###.", "#....", "#....", "#....", ".###.", "....."],
    'o': [".....", ".....", ".###.", "#...#", "#...#", "#...#", ".###.", "....."],
    'L': ["#....", "#....", "#....", "#....", "#....", "#....", "#####", "....."],
    'M': ["#...#", "##.##", "#.#.#", "#...#", "#...#", "#...#", "#...#", "....."],
    '_': [".....", ".....", ".....", ".....", ".....", ".....", "#####", "#####"],
}


BOLD = {
    'L': ["##....", "##....", "##....", "##....", "##....", "##....", "######", "......"],
    'M': ["##...##", "###.###", "##.#.##", "##...##", "##...##", "##...##", "##...##", "......."],
}


def glyph(ch, bold):
    src = BOLD[ch] if bold else G[ch]
    return [[c == '#' for c in r] + [False] for r in src]


def wordmark():
    cols = []
    for ch, bold in [('p', 0), ('i', 0), ('c', 0), ('o', 0), ('L', 1), ('L', 1), ('M', 1), ('_', 0)]:
        g = glyph(ch, bold)
        for x in range(len(g[0])):
            cols.append([g[y][x] for y in range(8)])
        cols.append([False] * 8)
    return [[cols[x][y] for x in range(len(cols))] for y in range(8)]


def png(path, px):
    h, w = len(px), len(px[0])
    raw = b''.join(b'\x00' + b''.join(bytes(c) for c in row) for row in px)

    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) +
                           chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def icon():
    """16x16: navy title strip, then 'pL' (L bold) and a cursor on pale blue."""
    px = [[LCD] * 16 for _ in range(16)]
    for y in range(4):
        for x in range(16):
            px[y][x] = INK
    p, L = glyph('p', 0), glyph('L', 1)
    for y in range(8):
        for x in range(5):
            if p[y][x]:
                px[6 + y][1 + x] = INK
        for x in range(6):
            if L[y][x]:
                px[5 + y][7 + x] = INK
    for x in range(13, 16):
        px[11][x] = px[12][x] = INK
    return px


def preview(scale=10, pad=4):
    wm = wordmark()
    h, w = len(wm) + 2 * pad, len(wm[0]) + 2 * pad
    out = []
    for y in range(h):
        row = []
        for x in range(w):
            on = pad <= y < pad + len(wm) and pad <= x < pad + len(wm[0]) and wm[y - pad][x - pad]
            row += [INK if on else LCD] * scale
        out += [row] * scale
    return out


if __name__ == '__main__':
    png(sys.argv[1], icon())
    if len(sys.argv) > 2:
        png(sys.argv[2], preview())
