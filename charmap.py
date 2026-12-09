"""Unicode <-> PicoLLM one-byte charset (must match ce/src/charset.h)."""
SPECIAL = {'π': 0x80, 'θ': 0x81, 'σ': 0x82, '√': 0x83, '°': 0x84,
           '±': 0x85, '≈': 0x86, '≤': 0x87, '≥': 0x88, '→': 0x89}
BACK = {v: k for k, v in SPECIAL.items()}


def to_bytes(s):
    out = bytearray()
    for ch in s:
        if ch in SPECIAL:
            out.append(SPECIAL[ch])
        else:
            o = ord(ch)
            assert o < 0x80, f"unsupported character {ch!r}"
            out.append(o)
    return bytes(out)


def from_bytes(b):
    return ''.join(BACK.get(c, chr(c)) for c in b)
