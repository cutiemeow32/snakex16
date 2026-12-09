#!/usr/bin/env python3
import os
from os import path
import sys
from PIL import Image
from common import GeneratedImageSource, RealImageSource, in_images, ImageSourceQueue
from icoutil.IcoFile import IcoFile
scriptdir = path.realpath(path.dirname(__file__))

files: ImageSourceQueue = ImageSourceQueue([
    RealImageSource(path="Snake Icon (16x16).png", size=16),
    RealImageSource(path="Snake Icon (32x32).png", size=32),
    RealImageSource(path="Snake Icon (48x48).png", size=48),
    GeneratedImageSource(source_size=48, dest_size=2304, nearest_resampling=True, write=False),
    GeneratedImageSource(source_size=16, dest_size=32, nearest_resampling=True, write=False),
    GeneratedImageSource(source_size=32, dest_size=20, nearest_resampling=False, write=True),
    GeneratedImageSource(source_size=16, dest_size=24, nearest_resampling=True, write=True),
    GeneratedImageSource(source_size=2304, dest_size=64, nearest_resampling=False, write=True),
    GeneratedImageSource(source_size=48, dest_size=96, nearest_resampling=True, write=True),
    GeneratedImageSource(source_size=2304, dest_size=128, nearest_resampling=False, write=True),
    GeneratedImageSource(source_size=2304, dest_size=256, nearest_resampling=False, write=True),
])
os.makedirs(path.join(scriptdir, "icons"), exist_ok=True)
images: list[Image.Image] = []
icondir = path.join(scriptdir, "icons", "winpng")
os.makedirs(icondir, exist_ok=True)
def write_icon(image: Image.Image) -> None:
    print(f"Writing icon size {image.width}x{image.height}..")
    image.save(path.join(icondir, f"{image.width}x{image.height}.png"))
for image in files:
    if isinstance(image, RealImageSource):
        print(f"Loading icon size {image.size}x{image.size}..")
    elif isinstance(image, GeneratedImageSource):
        print(f"Generating icon size {image.size}x{image.size} from source size {image.source_size}x{image.source_size} with {"NEAREST" if image.nearest_resampling else "BICUBIC"} resampling..")
    in_images[image.size] = image.load_image()
    if image.should_write:
        write_icon(in_images[image.size])
ico = IcoFile()
ico.add_png_dir(icondir)
ico.write(path.join(scriptdir, "icons", "snakex16.ico"))
