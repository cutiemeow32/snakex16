#!/usr/bin/env python3
import math
import sys
import os
import os.path as path
outdir = path.abspath(path.join(path.dirname(__file__), "..", "src"))
outfile = path.join(outdir, "sintable.bin")
with open(outfile, "wb+") as f:
	for i in range(0, 256):
		byte = bytearray()
		byte.append(int(((math.sin((i / 255) * math.pi * 2) + 1) / 2) * 255))
		print(byte[0])
		f.write(byte)