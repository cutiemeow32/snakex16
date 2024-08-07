.include "zsmkit.inc"
.import popa, popax
.export _zsm_init_engine, _zsm_setmem, _zsm_setfile, _zsm_loadpcm, _zsm_close, _zsm_play, _zsm_stop, _zsm_rewind, _zsm_setatten, _zsm_fill_buffers, _zsm_setlfs, _zsm_getstate, _zsm_setrate, _zsm_getrate, _zsm_setloop, _zsm_opmatten, _zsm_psgatten, _zsm_pcmatten, _zsm_set_int_rate, _zsm_tick, _zsm_setisr, _zsm_clearisr, _state_flags
.segment "CODE"
_zsm_init_engine:
	jsr zsm_init_engine
	rts
_zsm_setmem:
	tax
	phx
	jsr popax
	pha
	txa
	tay
	pla
	plx
	jsr zsm_setmem
	rts
_zsm_setfile:
	tax
	phx
	jsr popax
	pha
	txa
	tay
	pla
	plx
	jsr zsm_setfile
	rts
_zsm_loadpcm:
	tax
	phx
	jsr popax
	pha
	txa
	tay
	pla
	plx
	jsr zsm_loadpcm
	pha
	tya
	tax
	pla
	rts
_zsm_close:
	tax
	jsr zsm_close
	rts
_zsm_play:
	tax
	jsr zsm_play
	rts
_zsm_stop:
	tax
	jsr zsm_stop
	rts
_zsm_rewind:
	tax
	jsr zsm_rewind
	rts
_zsm_setatten:
	pha
	jsr popa
	tax
	pla
	jsr zsm_setatten
	rts
_zsm_fill_buffers:
	jsr zsm_fill_buffers
	rts
_zsm_setlfs:
	pha
	jsr popa
	tay
	jsr popa
	tax
	pla
	jsr zsm_setlfs
	rts
_zsm_getstate:
	tax
	phy
	jsr zsm_getstate
	php
	lda #0
	plp
	php
	bcc @notplaying
	ora #%01
@notplaying:
	plp
	php
	bne @done
	ora #%10
@done:
	plp
	ply
	ldx #0
	rts
_zsm_get_loop_count:
	tax
	jsr zsm_getstate
	pha
	tya
	tax
	pla
	rts
_zsm_setrate:
	tax
	phx
	jsr popax
	pha
	txa
	tay
	pla
	plx
	jsr zsm_setrate
	rts
_zsm_getrate:
	tax
	jsr zsm_getrate
	pha
	tya
	tax
	pla
	rts
_zsm_setloop:
	tax
	jsr popa
	cmp #0
	bne @loop
	clc
	bra :+
@loop:
	sec
:	jsr zsm_setloop
	rts
_zsm_opmatten:
	tax
	jsr popa
	tay
	jsr popa
	jsr zsm_opmatten
	rts
_zsm_psgatten:
	tax
	jsr popa
	tay
	jsr popa
	jsr zsm_psgatten
	rts
_zsm_pcmatten:
	tax
	jsr popa
	jsr zsm_pcmatten
	rts
_zsm_set_int_rate:
	tay
	jsr popa
	jsr zsm_set_int_rate
	rts
_zsm_tick:
	jsr zsm_tick
	rts
_zsm_setisr:
	jsr zsmkit_setisr
	rts
_zsm_clearisr:
	jsr zsmkit_clearisr
	rts
.segment "BSS"
_state_flags:
	.res 1
