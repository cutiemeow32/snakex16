.export _apple_zsm
.export _poison_zsm
.export _gameover_zsm
.export _menu_move_zsm
.export _menu_select_zsm
.export _fail_move_zsm
.segment "SFX"
fail_move_zsm:
	.incbin "fail_move.zsm"
apple_zsm:
	.incbin "apple.zsm"
poison_zsm:
	.incbin "drink_poison.zsm"
gameover_zsm:
	.incbin "game_over.zsm"
menu_move_zsm:
	.incbin "menu_move.zsm"
menu_select_zsm:
	.incbin "menu_select.zsm"
.segment "DATA"
_apple_zsm:
	.word apple_zsm
_poison_zsm:
	.word poison_zsm
_gameover_zsm:
	.word gameover_zsm
_menu_move_zsm:
	.word menu_move_zsm
_menu_select_zsm:
	.word menu_select_zsm
_fail_move_zsm:
	.word fail_move_zsm