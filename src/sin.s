.export _sin
.segment "CODE"
_sin:
    tax
    and #$80
    sta tmp+1
    txa
    and #$7F 
    tay
	lda sintable,y
    tax
    lda tmp+1
    beq @already_valid
    stx tmp
    lda #$FF
    sec
    sbc tmp
    tax
@already_valid:
    txa
	ldx #0
	rts
.segment "BSS"
tmp:
    .res 2
.segment "DATA"
sintable:
	.incbin "sintable.bin"
