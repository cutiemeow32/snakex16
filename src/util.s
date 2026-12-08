.export save_regs, load_regs
.segment "CODE"
save_regs:
	php
	sta reg_backup_a
	stx reg_backup_x
	sty reg_backup_y
	pla
	sta reg_backup_p
    rts
load_regs:
    ldx reg_backup_x
    ldy reg_backup_y
    lda reg_backup_p
    pha
    lda reg_backup_a
    ply
    rts
    
.segment "BSS"

reg_backup_a:
	.byte 0
reg_backup_x:
    .byte 0
reg_backup_y:
    .byte 0
reg_backup_p:
    .byte 0