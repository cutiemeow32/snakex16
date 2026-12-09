.export _sin
.segment "CODE"
_sin:
    tax
    and #$80
    sta tmp+1
    txa
    and #$40
    beq @is_first_or_third_quarter
    txa
    and #$3F
    sta tmp
    lda #$3F
    sec
    sbc tmp
    bra @load
@is_first_or_third_quarter:
    txa
    and #$3F
@load:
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
    .res 3
.segment "DATA"
sintable:
	.incbin "sintable.bin"
