.export _reboot
.export _poweroff
.segment "CODE"
_reboot:
	ldx #$42
	ldy #$02
	lda #$00
	jsr $FEC9
	rts 
_poweroff:
	ldx #$42
	ldy #$01
	lda #$00
	jsr $FEC9
	rts 