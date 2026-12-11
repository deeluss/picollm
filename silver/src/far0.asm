; PicoLLM Silver: install the far-call trampoline (first page only; see tramp.asm).
    SECTION code_compiler
    PUBLIC _far_install
    defc FAR_RAM = $BF58

_far_install:
    ld hl,tramp
    ld de,FAR_RAM
    ld bc,tramp_end-tramp
    ldir
    in a,(6)
    ld (FAR_RAM+6),a
    ret
tramp:
    BINARY "tramp.bin"
tramp_end:
