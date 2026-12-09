; PicoLLM inner kernel for the eZ80.
;
; unsigned int dot_u8(const uint8_t *a, const uint8_t *w, uint8_t nblk)
;   returns sum(a[i] * w[i]) for i < 32*nblk, as a 24-bit unsigned value.
;   a: activations (RAM, IY), w: weights (flash or RAM, IX).
;   Each step: two indexed loads, MLT (8x8 -> 16), ADD HL,BC.
;   BCU stays 0, so the 16-bit product adds cleanly into 24-bit HL.
;   The largest call (n = 256) peaks at 255*255*256 = 16,646,400 < 2^24.

	.section	.text,"ax",@progbits
	.assume	adl = 1

	.global	_dot_u8
	.type	_dot_u8, @function
_dot_u8:
	ld	iy, 0
	add	iy, sp
	ld	a, (iy + 9)		; nblk
	push	ix
	ld	ix, (iy + 6)		; w
	ld	iy, (iy + 3)		; a
	ld	bc, 0
	or	a, a
	sbc	hl, hl
	or	a, a
	jp	z, dot_u8_done
dot_u8_loop:
	ld	b, (ix + 0)
	ld	c, (iy + 0)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 1)
	ld	c, (iy + 1)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 2)
	ld	c, (iy + 2)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 3)
	ld	c, (iy + 3)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 4)
	ld	c, (iy + 4)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 5)
	ld	c, (iy + 5)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 6)
	ld	c, (iy + 6)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 7)
	ld	c, (iy + 7)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 8)
	ld	c, (iy + 8)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 9)
	ld	c, (iy + 9)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 10)
	ld	c, (iy + 10)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 11)
	ld	c, (iy + 11)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 12)
	ld	c, (iy + 12)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 13)
	ld	c, (iy + 13)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 14)
	ld	c, (iy + 14)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 15)
	ld	c, (iy + 15)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 16)
	ld	c, (iy + 16)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 17)
	ld	c, (iy + 17)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 18)
	ld	c, (iy + 18)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 19)
	ld	c, (iy + 19)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 20)
	ld	c, (iy + 20)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 21)
	ld	c, (iy + 21)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 22)
	ld	c, (iy + 22)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 23)
	ld	c, (iy + 23)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 24)
	ld	c, (iy + 24)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 25)
	ld	c, (iy + 25)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 26)
	ld	c, (iy + 26)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 27)
	ld	c, (iy + 27)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 28)
	ld	c, (iy + 28)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 29)
	ld	c, (iy + 29)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 30)
	ld	c, (iy + 30)
	mlt	bc
	add	hl, bc
	ld	b, (ix + 31)
	ld	c, (iy + 31)
	mlt	bc
	add	hl, bc
	lea	ix, ix + 32
	lea	iy, iy + 32
	dec	a
	jp	nz, dot_u8_loop
dot_u8_done:
	pop	ix
	ret
