#!/usr/bin/env python3
import os
from os import path
from PIL import Image

from common import GeneratedImageSource, RealImageSource, in_images

scriptdir = path.realpath(path.dirname(__file__))

files: list[GeneratedImageSource|RealImageSource] = [
    RealImageSource("Snake Icon (16x16).png", 16),
    RealImageSource("Snake Icon (32x32).png", 32),
    RealImageSource("Snake Icon (48x48).png", 48),
    GeneratedImageSource(48, 2304, True, False),
    GeneratedImageSource(16, 32, True, False),
    GeneratedImageSource(32, 20, False, True),
    GeneratedImageSource(16, 24, True, True),
    GeneratedImageSource(2304, 64, False, True),
    GeneratedImageSource(48, 96, True, True),
    GeneratedImageSource(2304, 128, False, True),
    GeneratedImageSource(48, 192, True, True),
    GeneratedImageSource(2304, 256, False, True),
    GeneratedImageSource(2304, 512, False, True),
    GeneratedImageSource(2304, 1024, False, True),
]
def write_icon(image: Image.Image) -> None:
    print(f"Writing icon size {image.width}x{image.height}..")
    icondir = path.join(scriptdir, "icons", "hicolor", f"{image.width}x{image.height}")
    os.makedirs(icondir, exist_ok=True)
    image.save(path.join(icondir, "snakex16.png"))
os.makedirs(path.join(scriptdir, "icons", "hicolor"), exist_ok=True)
for image in files:
    if isinstance(image, RealImageSource):
        print(f"Loading icon size {image.size}x{image.size}..")
    elif isinstance(image, GeneratedImageSource):
        print(f"Generating icon size {image.size}x{image.size} from source size {image.source_size}x{image.source_size} with {"NEAREST" if image.nearest_resampling else "BICUBIC"} resampling..")
    in_images[image.size] = image.load_image().copy()
    if image.should_write:
        write_icon(in_images[image.size])