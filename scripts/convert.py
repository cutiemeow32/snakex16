#!/usr/bin/env python3
from typing import Generator
import png
import os
import sys
import os.path as path
import io
import typing
class PaletteEntry:
	r: int
	g: int
	b: int
	def closeness_to(self, other: typing.Self):
		r_diff = other.r - self.r
		g_diff = other.g - self.g
		b_diff = other.b - self.b
		if r_diff < 0:
			r_diff *= -1
		if g_diff < 0:
			g_diff *= -1
		if b_diff < 0:
			b_diff *= -1
		return (((r_diff) << 16) + ((g_diff) << 8) + (b_diff))
	def write(self):
		output: bytearray = bytearray()
		bg: int = ((self.b >> 4) & 0xF) | (self.g & 0xF0)
		_r: int = (self.r >> 4) & 0xF
		output.append(bg)
		output.append(_r)
		return output
	def __init__(self, r: int, g: int, b: int):
		self.r = r
		self.g = g
		self.b = b
class VeraImage:
	palette: list[bytearray]
	tw: int
	th: int
	tiles: list[bytearray]
	def __init__(self, file: str):
		if file.endswith(".png"):
			self.palette = []
			self.tiles = []
			reader = png.Reader(filename=file)
			data = reader.asRGBA8()
			rows: list[bytearray] = []
			for i in data[2]:
				rows.append(i)
			width: int = data[0]
			height: int = data[1]
			tilew: int = int(width / 8)
			tileh: int = int(height / 8)
			for tiley in range(0, tileh):
				tileybase = tiley * 8
				for tilex in range(0, tilew):
					tilei = len(self.tiles)
					self.tiles.append(bytearray())
					imagetile = self.tiles[tilei]
					tilexbase = tilex * 32
					for y in range(0, 8):
						row = rows[(tiley * 8) + y]
						row = row[tilexbase:tilexbase+32]
						for x in range(0, 8):
							x2 = x * 4
							pixel = [row[x2], row[x2+1], row[x2+2], row[x2+3]]
							r: int = pixel[0]
							g: int = pixel[1]
							b: int = pixel[2]
							a: int = pixel[3]
							palcolor = PaletteEntry(r, g, b)
							palbytes = palcolor.write()
							if a < 128:
								imagetile.append(0)
							else:
								if self.palette.count(palbytes) == 0:
									self.palette.append(palbytes)
								imagetile.append(self.palette.index(palbytes) + 1)
class RawVeraBitmap:
	output: bytearray()
	palette: list[PaletteEntry]
	def __init__(self, file: str):
		if file.endswith(".png"):
			self.palette = []
			palname = file.removesuffix(".png") + ".bin"
			if path.exists(palname):
				with open(palname, "rb") as pal:
					for i in range(256):
						bytevalues = pal.read(2)
						bg = bytevalues[0]
						_r = bytevalues[1]
						b = (bg & 0xF) << 4
						g = bg & 0xF0
						r = (_r & 0xF) << 4
						entry: PaletteEntry = PaletteEntry(r, g, b)
						self.palette.append(entry)
			self.output = bytearray()
			reader = png.Reader(filename=file)
			data = reader.asRGBA8()
			rows: list[bytearray] = []
			for i in data[2]:
				rows.append(i)
			width: int = data[0]
			height: int = data[1]
			for y in range(0, height):
				row = rows[y]
				for x in range(0, width):
					x2 = x * 4
					pixel = [row[x2], row[x2+1], row[x2+2], row[x2+3]]
					r: int = pixel[0]
					g: int = pixel[1]
					b: int = pixel[2]
					a: int = pixel[3]
					if a < 128:
						self.output.append(0)
					else:
						closeness = 0xFFFFFFFF
						used_color: int = 1
						palcolor = PaletteEntry(r, g, b)
						for possibility in self.palette:
							possible_closeness = palcolor.closeness_to(possibility)
							if possible_closeness < closeness:
								closeness = possible_closeness
								used_color = self.palette.index(possibility)
						used_entry = self.palette[used_color]
						self.output.append(used_color)
scriptdir = path.abspath(path.dirname(__file__))
imgdir = path.abspath(path.join(scriptdir, "..", "res"))
fontdir = path.join(imgdir, 'font')
distimgdir = path.join(imgdir, 'dist')
outdir = path.abspath(path.join(scriptdir, '..'))
distimgfiles = os.listdir(distimgdir)
distdir = path.abspath(path.join(outdir, "dist"))
files = os.listdir(imgdir)
fontfiles = os.listdir(fontdir)
distbitmaps: dict[str, RawVeraBitmap] = {}
palette: list[bytearray] = []
images: dict[str, VeraImage] = {}
fonts: dict[str, VeraImage] = {}
for file in files:
	if file.endswith('.png'):
		file = path.join(imgdir, file)
		images[file] = VeraImage(file)
for file in fontfiles:
	if file.endswith('.png'):
		file = path.join(fontdir, file)
		fonts[file] = VeraImage(file)
for file in distimgfiles:
	if file.endswith('.png'):
		file = path.join(distimgdir	, file)
		distbitmaps[file] = RawVeraBitmap(file)
for file in images:
	outfile = path.join(outdir, path.basename(file).removesuffix('.png'))
	print("Writing file: " + outfile + ".BIN")
	outarr: bytearray = bytearray()
	with open(outfile + '.BIN', 'wb+') as f:
		outbyte = 0
		issecond = False
		for tile in images[file].tiles:
			for palidx in tile:
				if issecond:
					outbyte |= palidx & 0xF
					outarr.append(outbyte)
					outbyte = 0
				else:
					outbyte |= (palidx & 0xF) << 4
				issecond = not issecond
			if issecond:
				outarr.append(outbyte)
		f.write(outarr)
	with open(outfile + ".PAL.BIN", 'wb+') as f:
		print("Writing palette: " + outfile + ".PAL.BIN")
		outbytes = bytearray()
		outbytes.append(0xF0)
		outbytes.append(0xF)
		f.write(outbytes)
		for entry in images[file].palette:
			outbytes = entry
			f.write(outbytes)
for file in fonts:
	outfile = path.join(outdir, path.basename(file).removesuffix('.png'))
	print("Writing font file: " + outfile + ".BIN")
	outarr: bytearray = bytearray()
	with open(outfile + '.BIN', 'wb+') as f:
		outbyte = 0
		bitidx = 0
		for tile in fonts[file].tiles:
			for palidx in tile:
				if bitidx == 8:
					bitidx = 0
					outarr.append(outbyte)
					outbyte = 0
				outbyte |= (palidx & 1) << (7 - bitidx)
				bitidx += 1
		f.write(outarr)
for file in distbitmaps:
	if path.basename(file) == "TITLE.png":
		outfile = ".THUMB.png"
	else:
		outfile = file
	outfile = path.join(distdir, path.basename(outfile).removesuffix('.png') + ".ABM")
	print("Writing distributed bitmap file: " + outfile)
	outarr: bytearray = bytearray()
	with open(outfile, 'wb+') as f:
		f.write(distbitmaps[file].output)