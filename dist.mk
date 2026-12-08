.PHONY: dist
dist: $(PROGRAM_US) $(PROGRAM_GB) $(OUT_RES_FILES)
	cp $(PROGRAM_US) dist/SNKX16US.PRG
	cp $(PROGRAM_GB) dist/SNKX16GB.PRG
	cp US.LOC GB.LOC dist
	cp $(OUT_RES_FILES) dist
	cp $(ZSM_DEST_FILES) dist
	cp LICENSE dist
	rm -f dist.zip
	cd dist && zip ../dist.zip $(patsubst dist/%,%,$(wildcard dist/*)) $(OUT_RES_FILES) LICENSE $(PROGRAM_US) $(PROGRAM_GB) US.LOC GB.LOC $(ZSM_DEST_FILES) && cd ..
