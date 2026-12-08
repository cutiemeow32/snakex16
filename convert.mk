BPP4_RES_FILES = $(wildcard res/*.png)
FONT_FILES =  $(wildcard res/font/*.png)
OUT_BPP4_RES_FILES = $(patsubst res/%.png,%.BIN,$(BPP4_RES_FILES)) $(patsubst res/%.png,%.PAL.BIN,$(BPP4_RES_FILES))
OUT_FONT_FILES = $(patsubst res/font/%.png,%.BIN,$(FONT_FILES))
OUT_RES_FILES = $(OUT_BPP4_RES_FILES) $(OUT_FONT_FILES)
$(OUT_RES_FILES):
	@echo scripts/convert.py
	@$(PYTHON) ./scripts/convert.py
convert: $(OUT_RES_FILES)
$(PROGRAM_US): convert
$(PROGRAM_GB): convert
