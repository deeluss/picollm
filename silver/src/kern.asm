; PicoLLM Silver: Z80 dot-product kernels (inner loops unrolled 16 times).
;
; Products come from a table of quarter squares in RAM at $C000 (low bytes, 512) and
; $C200 (high bytes): q[s] = s*s/4 rounded down, s = 0..510.
;   kq_add: sum q[a[i] + b[i]]      kq_sub: sum q[|a[i] - b[i]|]
; so a.b = kq_add - kq_sub exactly, and a.b ~ (4 kq_add + n/2 - a.a - b.b) / 2.
; Arguments and result go through the C struct ka (silver/src/se_z80.c):
;   ka.a (+0), ka.b (+2), ka.n16 (+4), ka.page (+5), ka.res (+6, 32 bit)
; kq_add_flash reads b from flash page ka.page mapped at $8000-$BFFF (port 7), with
; interrupts off; a and the table must then be at $C000 or above, and ka is read
; before the switch (it may itself sit in $8000-$BFFF).

    SECTION code_compiler
    PUBLIC _kq_add, _kq_sub, _kq_add_flash
    EXTERN _ka

_kq_add:
    push ix
    ld de,(_ka)
    ld hl,(_ka+2)
    ld a,(_ka+4)
    call core_add
store:
    exx
    ld (_ka+6),hl
    ld a,c
    ld (_ka+8),a
    xor a
    ld (_ka+9),a
    pop ix
    ret

_kq_sub:
    push ix
    ld de,(_ka)
    ld hl,(_ka+2)
    ld a,(_ka+4)
    call core_sub
    jr store

_kq_add_flash:
    push ix
    ld a,i
    push af
    di
    in a,(7)
    push af
    ld de,(_ka)
    ld hl,(_ka+2)
    ld a,(_ka+4)        ; everything from ka before bank B leaves RAM (ka may live there)
    ld b,a
    ld a,(_ka+5)
    out (7),a
    ld a,b
    call core_add
    pop af
    out (7),a
    pop af
    jp po,ASMPC+4
    ei
    jr store

; core_add: in DE = a, HL = b, A = blocks of 16; out C':HL' = sum.  Uses all main and alt regs.
core_add:
    exx
    ld b,a
    ld hl,0
    ld c,l
    exx
core_add_top:
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    add a,(hl)
    inc hl
    ld c,a
    ld a,$60
    rla
    ld b,a
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    exx
    dec b
    exx
    jp nz,core_add_top
    ret

; core_sub: in DE = a, HL = b, A = blocks of 16; out C':HL' = sum.  Uses all main and alt regs.
core_sub:
    exx
    ld b,a
    ld hl,0
    ld c,l
    exx
core_sub_top:
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    ld a,(de)
    inc de
    sub (hl)
    jr nc,ASMPC+4
    neg
    inc hl
    ld c,a
    ld b,$C0
    ld a,(bc)
    exx
    ld e,a
    exx
    set 1,b
    ld a,(bc)
    exx
    ld d,a
    add hl,de
    jr nc,ASMPC+3
    inc c
    exx
    exx
    dec b
    exx
    jp nz,core_sub_top
    ret

