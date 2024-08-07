.include "zsmkit.inc"
.include "x16.inc"
.export _set_vsync_isr
.export _clear_vsync_isr
.export _get_vsync_count
.segment "CODE"
_set_vsync_isr:
	nop
	php
	sei
	lda #$ea
	sta _clear_vsync_isr ; Ungate clear_vsync_isr
	lda #$60
	sta _set_vsync_isr ; Gate set_vsync_isr
	lda X16::Vec::IRQVec
	sta _old_isr+1
	lda X16::Vec::IRQVec+1
	sta _old_isr+2
	lda #<vsync_isr
	sta X16::Vec::IRQVec
	lda #>vsync_isr
	sta X16::Vec::IRQVec+1
	stz vsync_count
	plp
	rts
_clear_vsync_isr:
	rts
	php
	sei
	lda #$60
	sta _clear_vsync_isr ; Gate clear_vsync_isr
	lda #$ea
	sta _set_vsync_isr ; Ungate set_vsync_isr
	lda _old_isr+1
	sta X16::Vec::IRQVec
	lda _old_isr+2
	sta X16::Vec::IRQVec+1
	plp
	rts
vsync_isr:
	lda $9F27
	and #1
	cmp #0
	beq @end
	lda X16::Reg::RAMBank
	sta _old_bank
	lda #3
	sta X16::Reg::RAMBank
	lda #0
	jsr zsm_tick
	lda _old_bank
	sta X16::Reg::RAMBank
	lda $9F27
	ora #1
	sta $9F27
	lda vsync_count
	inc
	sta vsync_count
@end:
_old_isr:
	jmp $FFFF
_get_vsync_count:
	lda vsync_count
	stz vsync_count
	ldx #0
	rts
.segment "BSS"
_old_bank:
	.res 1
vsync_count:
	.res 1