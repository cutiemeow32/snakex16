.export _sin
.segment "CODE"
_sin:
	tay
	lda sintable,y
	ldx #0
	rts
.segment "DATA"
sintable:
	.incbin "sintable.bin"