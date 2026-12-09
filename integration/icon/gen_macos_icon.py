#!/usr/bin/env python3
import os
from os import path
import io
import sys
from PIL import Image
from common import GeneratedImageSource, RealImageSource, in_images
import icnsutil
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
    GeneratedImageSource(32, 18, False, True),
]
os.makedirs(path.join(scriptdir, "icons"), exist_ok=True)
icon = icnsutil.IcnsFile()
def write_icon(image: Image.Image) -> None:
    global icon
    print(f"Writing icon size {image.width}x{image.height}..")
    bytesio = io.BytesIO()
    image.save(bytesio, format="png")
    data = bytesio.getvalue()
    key1 = None
    key2 = None
    key3 = None
    match image.width:
        case 1024:
            key1 = "ic10"
        case 512:
            key1 = "ic14"
            key2 = "ic09"
        case 256:
            key1 = "ic13"
            key2 = "ic08"
        case 128:
            key1 = "ic12"
            key2 = "ic07"
        case 24:
            key1 = "sb24"
        case 18:
            key1 = "icsB"
        case 48:
            key1 = "SB24"
        case 32:
            key1 = "ic11"
    for key in [key for key in [key1, key2, key3] if key != None]:
        icon.add_media(key=key, file=f"{image.width}x{image.height}.png", data=data)
for image in files:
    if isinstance(image, RealImageSource):
        print(f"Loading icon size {image.size}x{image.size}..")
    elif isinstance(image, GeneratedImageSource):
        print(f"Generating icon size {image.size}x{image.size} from source size {image.source_size}x{image.source_size} with {"NEAREST" if image.nearest_resampling else "BICUBIC"} resampling..")
    in_images[image.size] = image.load_image()
    if image.should_write:
        write_icon(in_images[image.size])
icon.write(path.join(scriptdir, "icons", "snakex16.icns"))