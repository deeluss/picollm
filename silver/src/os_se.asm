; PicoLLM Silver: TI-OS calls for the C code (IY stays the OS flag pointer throughout:
; the C code is compiled with --reserve-regs-iy).  Every call saves IX, the C code's
; frame pointer: the OS routines are documented as destroying all registers.
    SECTION code_compiler
    PUBLIC _os_GetCSC, _lcd_update, _mem_free, _ram_insert, _ram_delete, _os_find
    PUBLIC _run_on_stack, _cpu_fast

    defc OP1 = $8478
    defc userMem = $9D95
    defc asm_prgm_size = $89FB

; uint8_t os_GetCSC(void)
_os_GetCSC:
    push ix             ; OS calls may destroy IX (the C frame pointer)
    rst $28
    defw $4018
    pop ix
    ld l,a
    ld h,0
    ret

; void lcd_update(void): plotSScreen -> LCD
_lcd_update:
    push ix             ; OS calls may destroy IX (the C frame pointer)
    rst $28
    defw $486A
    pop ix
    ret

; uint16_t mem_free(void)
_mem_free:
    push ix             ; OS calls may destroy IX (the C frame pointer)
    rst $28
    defw $42E5
    pop ix
    ret

; int ram_insert(uint16_t n): n bytes at userMem; 0 if not enough memory
_ram_insert:
    pop bc
    pop hl
    push hl
    push bc
    push hl
    push ix             ; OS calls may destroy IX (the C frame pointer)
    rst $28
    defw $42FD          ; EnoughMem: carry if not enough
    pop ix
    pop hl
    jr c,ri_no
    push hl
    ld de,userMem
    push ix             ; OS calls may destroy IX (the C frame pointer)
    rst $28
    defw $42F7          ; InsertMem
    pop ix
    pop hl
    ld (asm_prgm_size),hl
    ld hl,1
    ret
ri_no:
    ld hl,0
    ret

; void ram_delete(uint16_t n)
_ram_delete:
    pop bc
    pop de
    push de
    push bc
    ld hl,userMem
    push ix             ; OS calls may destroy IX (the C frame pointer)
    rst $28
    defw $4357          ; DelMem
    pop ix
    ld hl,0
    ld (asm_prgm_size),hl
    ret

; int os_find(const uint8_t *op1, uint16_t *res): ChkFindSym on a 9-byte OP1 image;
; res[0] = page (0: in RAM), res[1] = address.  Returns 1 if found.
_os_find:
    pop bc
    pop hl
    pop de
    push de
    push hl
    push bc
    push de
    ld de,OP1
    ld bc,9
    ldir
    push ix             ; OS calls may destroy IX (the C frame pointer)
    rst $28
    defw $42F1          ; ChkFindSym
    pop ix
    pop hl
    jr c,of_no
    ld (hl),b
    inc hl
    ld (hl),0
    inc hl
    ld (hl),e
    inc hl
    ld (hl),d
    ld hl,1
    ret
of_no:
    ld hl,0
    ret

; void run_on_stack(void (*fn)(void), void *top): call fn with SP = top
_run_on_stack:
    pop bc
    pop hl
    pop de
    push de
    push hl
    push bc
    ld (ros_save),sp
    ex de,hl
    ld sp,hl
    ex de,hl
    ld de,ros_back
    push de
    jp (hl)
ros_back:
    ld sp,(ros_save)
    ret

; void cpu_fast(int on): 15 MHz (port $20) on the Silver Edition
_cpu_fast:
    pop bc
    pop hl
    push hl
    push bc
    ld a,l
    out ($20),a
    ret

    SECTION bss_compiler
ros_save:
    defs 2
