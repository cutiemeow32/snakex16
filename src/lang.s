.export _snake_colour_text, _next_language_text, _lang_start
.segment "LANG_US"
.dword snake_colour_us, use_british_english
snake_colour_us:
    .byte "Snake color:",0
use_british_english:
    .byte "Use British English",0
.segment "LANG_GB"
.dword snake_colour_gb, use_american_english
snake_colour_gb:
    .byte "Snake colour:",0
use_american_english:
    .byte "Use American English",0
.segment "LANG"
_lang_start:
_snake_colour_text:
    .dword 0
_next_language_text:
    .dword 0