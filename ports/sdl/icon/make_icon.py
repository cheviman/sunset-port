#!/usr/bin/env python3
# Name:        make_icon.py
# Description: the executable's icon on Windows, from a picture of the player's own (local/, never committed): an .ico
#              of the sizes Windows asks for, which CMakeLists.txt compiles into the window port (SDL gives it to the
#              window too). tmnt-port's tools/make_icon.py --ico; where this Python has no Pillow (CMake finds one of
#              its own), the .png goes into the .ico as it is
# Version:     0.1.0
# Created:     10-12-2026
# Modified:    10-12-2026
# Author:      Sebastian Toyos
"""Usage: python ports/sdl/icon/make_icon.py PICTURE ICO"""
import struct
import sys
from pathlib import Path

try:
    from PIL import Image
except ImportError:
    Image = None

ICO_SIZES = [16, 24, 32, 48, 64, 128, 256]
PNG_START = bytes([0x89]) + b"PNG"


def picture_ico(picture, ico):
    """The .ico of 'picture', made square with nothing around it where it is not."""
    image = Image.open(picture).convert("RGBA")
    side = max(image.size)
    square = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    square.paste(image, ((side - image.width) // 2, (side - image.height) // 2))
    Path(ico).parent.mkdir(parents=True, exist_ok=True)
    square.resize((256, 256), Image.LANCZOS).save(ico, sizes=[(size, size) for size in ICO_SIZES])


def png_ico(picture, ico):
    """The .ico of one picture, the .png as it is (Windows Vista on): square, 256 x 256 at most; Windows scales it for
    the smaller sizes."""
    data = Path(picture).read_bytes()
    if data[:4] != PNG_START:
        sys.exit(f"{picture}: not a .png (without Pillow only a .png can be made an icon)")
    width, height = struct.unpack(">II", data[16:24])
    if width != height or width > 256:
        sys.exit(f"{picture}: {width} x {height} (without Pillow it has to be square, 256 x 256 at most)")
    # (ICONDIR: one image; ICONDIRENTRY: 256 is written 0, 32 bits a pixel, the .png after these 22 bytes)
    entry = struct.pack("<BBBBHHII", width % 256, height % 256, 0, 0, 1, 32, len(data), 22)
    Path(ico).parent.mkdir(parents=True, exist_ok=True)
    Path(ico).write_bytes(struct.pack("<HHH", 0, 1, 1) + entry + data)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    (picture_ico if Image else png_ico)(sys.argv[1], sys.argv[2])
