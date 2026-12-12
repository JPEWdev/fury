#! /usr/bin/env python3
#
# SPDX-License-Identifier: MIT
#

import sys
import argparse
import zipfile
import json
import binascii
import math
import re
from pathlib import Path

MAX_DEFAULT_PALETTE_NAME = 60


def write_section(f, name, data):
    bindata = data.to_bytes()
    f.write(b"#>")
    l = len(bindata)
    f.write(f"${l:08X} ".encode("utf-8"))
    crc = binascii.crc32(bindata)
    f.write(f"${crc:08X} ".encode("utf-8"))
    f.write(name.encode("utf-8"))
    f.write(b"\n")
    f.write(bindata)


class DataBuffer(object):
    def __init__(self, bpp):
        self.data = []
        self.bit = 8
        self.bpp = bpp

    def add_data(self, b):
        self.data.append(b)

    def add_pixel(self, b):
        if self.bit == 8:
            self.data.append(0)
            self.bit = 0

        self.data[-1] = (self.data[-1] << self.bpp) | b
        self.bit += self.bpp

    def to_bytes(self):
        return b"".join(int.to_bytes(b) for b in self.data)


def handle_version_7(args, data, pxo, out_f):
    max_val = 1 << args.bpp
    bpp_pow2 = int(math.log2(args.bpp))

    width = data["size_x"]
    height = data["size_y"]
    width_pow2 = math.log2(width)
    height_pow2 = math.log2(height)

    if not width_pow2.is_integer():
        print(f"ERROR: Width must be a power of 2. Got {width}")
        return 1

    if not height_pow2.is_integer():
        print(f"ERROR: Height must be a power of 2. Got {height}")
        return 1

    if args.palette:
        default_palette = (
            "ROM:" + args.name + ":" + data["project_current_palette_name"]
        )
    else:
        default_palette = ""

    if len(default_palette) > MAX_DEFAULT_PALETTE_NAME - 1:
        print(
            f"Default palette name '{default_palette}' is too long. Only {MAX_DEFAULT_PALETTE_NAME - 1} characters are allowed"
        )
        return 1

    pxo_version = data["pxo_version"]

    out_f.write(b"#!RP6502\n")
    for layer_idx, layer in enumerate(data["layers"]):
        d = DataBuffer(args.bpp)

        d.add_data(int(width_pow2))
        d.add_data(int(height_pow2))
        d.add_data(bpp_pow2)
        d.add_data(len(data["frames"]))
        for c in default_palette:
            d.add_data(ord(c))

        for _ in range(MAX_DEFAULT_PALETTE_NAME - len(default_palette)):
            d.add_data(0)

        for idx, frame_data in enumerate(data["frames"]):
            if pxo_version >= 8:
                if m := re.match(
                    r"Vector2i\((?P<width>\d+),\s*(?P<height>\d+)\)",
                    frame_data["cels"][0]["image_size"],
                ):
                    image_width = int(m.group("width"))
                    image_height = int(m.group("height"))
                else:
                    print(f"Bad size {frame_data['cels'][0]['image_size']!r}")
                    return 1

                if m := re.match(
                    r"\((?P<x>\d+),\s*(?P<y>\d+)\)", frame_data["cels"][0]["offset"]
                ):
                    image_offset_x = int(m.group("x"))
                    image_offset_y = int(m.group("y"))
                else:
                    print(f"Bad offset {frame_data['cels'][0]['offset']!r}")
                    return 1

            else:
                image_width = width
                image_height = height
                image_offset_x = 0
                image_offset_y = 0

            with pxo.open(
                f"image_data/frames/{idx + 1}/indices_layer_{layer_idx + 1}"
            ) as f:
                #print(f"{image_offset_x},{image_offset_y} {image_width},{image_height}")
                for y in range(image_offset_y):
                    for x in range(width):
                        d.add_pixel(0)

                for y in range(image_height):
                    for x in range(image_offset_x):
                        d.add_pixel(0)

                    for x in range(image_width):
                        b = int.from_bytes(f.read(1))
                        if b >= max_val:
                            print(
                                f"ERROR: Frame {idx + 1} ({x},{y}) has value {b} >= {max_val}"
                            )
                            return 1
                        d.add_pixel(b)

                    for x in range(width - (image_width + image_offset_x)):
                        d.add_pixel(0)

                for y in range(height - (image_height + image_offset_y)):
                    for x in range(width):
                        d.add_pixel(0)

        if len(data["layers"]) == 1:
            write_section(out_f, args.name, d)
        else:
            write_section(out_f, args.name + ":" + layer["name"], d)

    if args.palette:
        for p in data["palettes"]:
            name = list(p.keys())[0]
            image_palette_data = json.loads(p[name])
            colors = [0] * (1 << args.bpp)
            for c in image_palette_data["colors"]:
                if c["index"] >= len(colors):
                    print(
                        f"ERROR: Palette index '{name}':{c['index']} is out of range. Maximum allowed index is {len(palette_data) - 1}"
                    )
                    return 1

                if c["index"] + 1 == len(colors):
                    print(f"WARNING: Color '{name}':{c['index']} ignored")
                    continue

                m = re.match(
                    r"^\((?P<red>\d+\.\d+), (?P<green>\d+.\d+), (?P<blue>\d+.\d+), (?P<alpha>\d+.\d+)\)$",
                    c["color"],
                )
                if m is None:
                    print(f"ERROR: {c['color']} Did not match color Regex")
                    return 1

                red = min(int(0x1F * float(m.group("red"))), 0x1F)
                green = min(int(0x1F * float(m.group("green"))), 0x1F)
                blue = min(int(0x1F * float(m.group("blue"))), 0x1F)
                alpha = min(float(m.group("alpha")), 0x1F)

                color = (blue << 11) | (green << 6) | red

                if alpha == 1.0:
                    color |= 1 << 5
                elif alpha != 0.0:
                    print(
                        f"Alpha value {alpha} for palette index {c['index']} not allowed. Must be 1.0 or 0.0"
                    )
                    return 1
                colors[c["index"] + 1] = color

            d = DataBuffer(args.bpp)
            d.add_data(bpp_pow2)
            for c in colors:
                d.add_data(c & 0xFF)
                d.add_data((c >> 8) & 0xFF)

            write_section(out_f, args.name + ":" + name, d)

    return 0


def main():
    parser = argparse.ArgumentParser(
        description="Convert Pixorama file to Picocomputer file"
    )
    parser.add_argument("infile", help="Input Pixelorama file (.pxo)", type=Path)
    parser.add_argument("outfile", help="Output RP6502 file (.rp6502)", type=Path)
    parser.add_argument("name", help="Asset name")
    parser.add_argument(
        "-b",
        "--bpp",
        help="Bits per pixel. Default is %(default)s",
        type=int,
        default=8,
        choices=(1, 2, 4, 8),
    )
    parser.add_argument(
        "--no-palette",
        dest="palette",
        action="store_false",
        help="Do not add palette",
    )

    args = parser.parse_args()

    with args.outfile.open("wb") as out_f, zipfile.ZipFile(args.infile) as pxo:
        with pxo.open("data.json") as f:
            data = json.load(f)

        pxo_version = data["pxo_version"]
        if pxo_version in (6, 7, 8):
            return handle_version_7(args, data, pxo, out_f)
        print(f"Unknown PXO version {pxo_version}")
        return 1

    return 0


if __name__ == "__main__":
    sys.exit(main())
