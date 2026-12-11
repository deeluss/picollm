; PicoLLM Silver: far calls between Flash App pages.  Assembled at FAR_RAM ($BF58, user
; RAM below $C000 where the OS lets code run) and copied there by far_install.
;   FAR_RAM+0  far call: A = page index (0 = the app's first page), HL = target address;
;              the caller's C arguments stay on the stack exactly as for a near call
;   FAR_RAM+3  longjmp tail: A = page to map, BC = address to continue at
;   FAR_RAM+6  flash page of the app's first page (pages count down from it)
;   FAR_RAM+7  far stack pointer: (page, return address) of each far call in progress
    org $BF58

    jp farcall
    jp ljtail
page0:
    defb 0
fsp:
    defw fstack

farcall:
    ld (fc_jp+1),hl
    ld c,a
    ld hl,(fsp)
    in a,(6)
    ld (hl),a
    inc hl
    pop de
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld (fsp),hl
    ld a,(page0)
    sub c
    out (6),a
fc_jp:
    call 0
    push hl
    push de
    ld hl,(fsp)
    dec hl
    ld d,(hl)
    dec hl
    ld e,(hl)
    dec hl
    ld a,(hl)
    ld (fsp),hl
    out (6),a
    ld (fc_ret+1),de
    pop de
    pop hl
fc_ret:
    jp 0

ljtail:
    out (6),a
    push bc
    ret

fstack:
    defs 60
