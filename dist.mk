.PHONY: dist
dist: $(PROGRAMS) $(LOCALE_FILES) $(OUT_RES_FILES) $(ZSM_DEST_FILES) LICENSE
	cp $(PROGRAMS) dist/
	cp $(LOCALE_FILES) dist
	cp $(OUT_RES_FILES) dist
	cp $(ZSM_DEST_FILES) dist
	cp LICENSE SFX.BIN ZSMKIT.BIN dist
	rm -f dist.zip
	cd dist && zip ../dist.zip $(patsubst dist/%,%,$(wildcard dist/*)) $(OUT_RES_FILES) LICENSE $(PROGRAMS) $(LOCALE_FILES) $(ZSM_DEST_FILES) SFX.BIN ZSMKIT.BIN && cd ..
