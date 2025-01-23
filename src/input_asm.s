.export _update_inputs, _inputs_pressed, _inputs_just_pressed, _inputs_just_released, _inputs_kbd_pressed, _kbd_actions, _timers
.import _jiffies, _update_kbd_actions
.segment "CODE"
get_inputs:
	stz _inputs
	stz _inputs+1
	jsr $FF56
	cpy #$FF
	beq :+
	sta _inputs
	stx _inputs+1
	lda _inputs
	eor #$FF
	sta _inputs
	lda _inputs+1
	lsr
	lsr
	lsr
	lsr
	eor #$FF
	sta _inputs+1
:	rts
.macro update_cur_actions joyid
	pha
	phx
	phy
	lda #joyid
	jsr get_inputs
	lda _cur_actions
	ora _inputs
	sta _cur_actions
	lda _cur_actions+1
	ora _inputs+1
	sta _cur_actions+1
	ply
	plx
	pla
.endmacro
_update_inputs:
	lda _cur_actions
	sta _prev_actions
	lda _cur_actions+1
	sta _prev_actions+1
	stz _cur_actions
	stz _cur_actions+1
	update_cur_actions 0
	update_cur_actions 1
	update_cur_actions 2
	update_cur_actions 3
	update_cur_actions 4
	jsr _update_kbd_actions
	rts
_inputs_pressed:
	lda _cur_actions
	ldx _cur_actions+1
	rts
_inputs_just_pressed:
	lda _prev_actions
	eor #$FF
	sta _inputs
	lda _prev_actions+1
	eor #$FF
	sta _inputs+1
	lda _cur_actions+1
	and _inputs+1
	tax
	lda _cur_actions
	and _inputs
	rts
_inputs_just_released:
	lda _cur_actions
	eor #$FF
	sta _inputs
	lda _cur_actions+1
	eor #$FF
	sta _inputs+1
	lda _prev_actions+1
	and _inputs+1
	tax
	lda _prev_actions
	and _inputs
	rts
_inputs_kbd_pressed:
	lda _kbd_actions
	ldx _kbd_actions+1
	rts
.segment "DATA"
bitmask:
	.byte $01, $02, $04, $08, $10, $20, $40, $80
.segment "BSS"
_cur_actions:
	.res 2
_prev_actions:
	.res 2
_kbd_actions:
	.res 2
_inputs:
	.res 2
_timers:
	.res 16