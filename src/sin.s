.export _sin
.segment "CODE"
_sin:
	tax
	lsr
	tay
	lda sintable,y
	tay
	txa
	and #1
	tya
	bne :+
	asl
	asl
	asl
	asl
:   and #$F0
	ldx #0
	rts
.segment "DATA"
sintable:
	.incbin "sintable.bin"