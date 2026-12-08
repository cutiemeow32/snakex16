#!/usr/bin/env python3
import math
import sys
import os
import os.path as path
outdir = path.abspath(path.join(path.dirname(__file__), "..", "src"))
outfile = path.join(outdir, "sintable.bin")
with open(outfile, "wb+") as f:
	for i in range(0, 256, 2):
		byte = bytearray()
		tmp = 0
		for j in range(2):
			tmp <<= 4
			tmp |= int(((math.sin(((i+j) / 255) * math.pi * 2) + 1) / 2) * 16) 
		byte.append(tmp)
		f.write(byte)