.PHONY: dist
dist: $(PROGRAM) $(OUT_RES_FILES)
	cp $(PROGRAM) dist/SNAKEX16.PRG
	cp $(OUT_RES_FILES) dist
	cp $(ZSM_DEST_FILES) dist
	cp LICENSE dist
	rm -f dist.zip
	cd dist && zip ../dist.zip $(patsubst dist/%,%,$(wildcard dist/*)) $(OUT_RES_FILES) LICENSE SNAKEX16.PRG $(ZSM_DEST_FILES) && cd ..
