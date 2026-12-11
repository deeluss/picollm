; PicoLLM Silver: copy from flash (any page) to RAM.  Arguments in the page's C struct ka
; (see se_z80.c): ka.a = RAM destination ($C000 or above), ka.b = source at $8000-$BFFF,
; ka.page = flash page, ka.res = byte count (16 bit).
    SECTION code_compiler
    PUBLIC _fl_copy
    EXTERN _ka

; fl_copy: copy the 16-bit count at ka.res bytes from flash page ka.page, address ka.b
; ($8000-$BFFF), to RAM at ka.a (which must be at $C000 or above)
_fl_copy:
    ld a,i
    push af
    di
    in a,(7)
    push af
    ld de,(_ka)
    ld hl,(_ka+2)
    ld bc,(_ka+6)
    ld a,(_ka+5)
    out (7),a
    ldir
    pop af
    out (7),a
    pop af
    ret po
    ei
    ret

