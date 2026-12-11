; PicoLLM Silver: setjmp/longjmp that also restore the Flash App page and far stack.
; pjmp_buf: SP after return (2), return address (2), IX (2), page (1), far stack (2)
    SECTION code_compiler
    PUBLIC _psetjmp, _plongjmp
    defc FAR_LJ = $BF58+3
    defc FAR_FSP = $BF58+7

_psetjmp:
    pop bc
    pop hl
    push hl
    push bc
    ex de,hl
    ld hl,2
    add hl,sp
    ex de,hl
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld (hl),c
    inc hl
    ld (hl),b
    inc hl
    push ix
    pop de
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    in a,(6)
    ld (hl),a
    inc hl
    ld de,(FAR_FSP)
    ld (hl),e
    inc hl
    ld (hl),d
    ld hl,0
    ret

_plongjmp:
    pop bc
    pop hl
    pop de
    ld a,d
    or e
    jr nz,lj1
    inc de
lj1:
    push de
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    push bc
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl
    push bc
    pop ix
    pop bc
    ld a,(hl)
    inc hl
    push af
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    ld (FAR_FSP),hl
    pop af
    pop hl
    ex de,hl
    ld sp,hl
    ex de,hl
    jp FAR_LJ
