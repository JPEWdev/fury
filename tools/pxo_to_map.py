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
import struct
import re
from pathlib import Path
from contextlib import contextmanager

MESSAGE_ATTR = [
    2,
]

MESSAGE_BOX_WIDTH = 34


def write_section(f, name, data):
    f.write(b"#>")
    l = len(data)
    f.write(f"${l:08X} ".encode("utf-8"))
    crc = binascii.crc32(data)
    f.write(f"${crc:08X} ".encode("utf-8"))
    f.write(name.encode("utf-8"))
    f.write(b"\n")
    f.write(data)


def foreach_tile_pixel(pxo, tileset_idx, num_tiles, tile_width, tile_height):
    for tile_idx in range(num_tiles):
        with pxo.open(f"tilesets/{tileset_idx}/{tile_idx}") as f:
            for y in range(tile_height):
                for x in range(tile_width):
                    r, g, b, a = struct.unpack("BBBB", f.read(4))
                    color = ((b >> 3) << 11) | ((g >> 3) << 6) | (r >> 3)
                    if a:
                        color |= 1 << 5
                    yield color


class BitPack(object):
    def __init__(self, data, bpp):
        self.data = data
        self.bpp = bpp
        self.bit = 8

    def add_data(self, b):
        if self.bit == 8:
            self.data.append(0)
            self.bit = 0

        self.data[-1] = (self.data[-1] << self.bpp) | b
        self.bit += self.bpp


class DataFile(object):
    def __init__(self, name):
        self.header_data = bytearray()
        self.data = bytearray()
        self.segments = []
        self.name = name

    def add_header(self, fmt, *args):
        self.header_data += struct.pack(fmt, *args)

    def add_data(self, d):
        self.data += d

    @contextmanager
    def segment(self):
        offset = len(self.data)
        yield
        self.segments.append((offset, len(self.data) - offset))

    def write(self, f):
        d = self.header_data
        hdr_size = len(self.header_data) + len(self.segments) * 4
        for offset, length in self.segments:
            d += struct.pack("<HH", hdr_size + offset, length)
        write_section(f, self.name, d + self.data)

    @contextmanager
    def bit_pack(self, bpp):
        yield BitPack(self.data, bpp)


def main():
    parser = argparse.ArgumentParser("Convert PXO to map data")
    parser.add_argument("datafile", type=Path, help="Input Data file (.pxo)")
    parser.add_argument("configfile", type=Path, help="Input Config file (.json)")
    parser.add_argument("outfile", type=Path, help="Output map data file (.rp6502)")
    parser.add_argument("name", help="Map name")
    parser.add_argument(
        "--mob-config", type=Path, help="MOB config file (.json)", required=True
    )

    args = parser.parse_args()

    with args.configfile.open("r") as f:
        config = json.load(f)

    with args.mob_config.open("r") as f:
        mob_config = json.load(f)

    with args.outfile.open("wb") as out_f, zipfile.ZipFile(args.datafile) as pxo:
        out_f.write(b"#!RP6502\n")
        with pxo.open("data.json") as f:
            data = json.load(f)

        tile_layers = []
        tile_layer_tileset = set()
        attribute_layers = []
        messages = set()

        for idx, layer in enumerate(data["layers"]):
            if layer["type"] != 3:
                continue
            if layer["name"].lower() == "attributes":
                attribute_layers.append(idx)
            else:
                tile_layers.append(idx)
                tile_layer_tileset.add(layer["tileset_index"])

        if len(tile_layer_tileset) != 1:
            print("Only one tileset is allowed")
            return 1

        tile_layer_tileset = tile_layer_tileset.pop()

        if len(tile_layers) > 3:
            print("Only 3 tile layers are allowed")
            return 1

        if not tile_layers:
            print("No tile layers defined")
            return 1

        if len(attribute_layers) > 1:
            print("Only one attribute layer is allowed")
            return 1

        num_tiles = data["tilesets"][tile_layer_tileset]["tile_amount"]

        if m := re.match(
            r"\((\d+), (\d+)\)", data["tilesets"][tile_layer_tileset]["tile_size"]
        ):
            tile_width = int(m.group(1))
            tile_height = int(m.group(2))
            if tile_width != tile_height or tile_width not in (8, 16):
                print(f"Bad tile size {tile_width}x{tile_height}")
                return 1
        else:
            print(f"Bad tile size {data['tilesets'][tile_layer_tileset]['tile_size']}")
            return 1

        map_width_tiles = int(data["size_x"] / tile_width)
        map_height_tiles = int(data["size_y"] / tile_height)

        palette = [0x0000]

        for color in foreach_tile_pixel(
            pxo, tile_layer_tileset, num_tiles, tile_width, tile_height
        ):
            try:
                color_idx = palette.index(color)
            except ValueError:
                color_idx = len(palette)
                palette.append(color)

        bpp_pow2 = ((len(palette) - 1).bit_length() - 1).bit_length()
        bpp = 2**bpp_pow2

        txt_data = DataFile(args.name + ".txt")

        map_data = DataFile(args.name)
        map_data.add_header(
            "BBBBBB31s",
            bpp_pow2,
            int(math.log2(tile_width)),
            num_tiles,
            map_width_tiles,
            map_height_tiles,
            len(data["frames"]),
            ("ROM:" + txt_data.name).encode("utf-8"),
        )

        # Pad palette to correct size
        palette += [0] * (2**bpp - len(palette))
        with map_data.segment():
            for p in palette:
                map_data.add_data(struct.pack("<H", p))

        with map_data.segment(), map_data.bit_pack(bpp) as bit:
            for color in foreach_tile_pixel(
                pxo, tile_layer_tileset, num_tiles, tile_width, tile_height
            ):
                color_idx = palette.index(color)
                bit.add_data(color_idx)

        with map_data.segment():
            for layer_idx in attribute_layers:
                cells = data["frames"][0]["cels"][layer_idx]
                for y in range(map_height_tiles):
                    for x in range(map_width_tiles):
                        attr = cells["cell_data"][f"({x}, {y})"]["index"]
                        map_data.add_data(struct.pack("B", attr))
                        if attr in MESSAGE_ATTR:
                            messages.add(MESSAGE_ATTR.index(attr))

        with map_data.segment():
            for mob in config.get("mobs", []):

                for idx, m in enumerate(mob_config["mobs"], start=1):
                    if mob["type"] == m["name"]:
                        map_data.add_data(
                            struct.pack("BBBB", idx, mob["tile_x"], mob["tile_y"], 0)
                        )
                        break
                else:
                    print(f"Unknown mob type {mob['type']!r}")
                    return 1

        for frame_idx, frame in enumerate(data["frames"]):
            for cell_idx in tile_layers:
                cells = frame["cels"][cell_idx]
                with map_data.segment():
                    for y in range(map_height_tiles):
                        for x in range(map_width_tiles):
                            c = cells["cell_data"][f"({x}, {y})"]
                            if c["flip_h"] or c["flip_v"]:
                                print(
                                    f"Cell {frame_idx}.{cell_idx}.[{x}, {y}] is flipped which is not allowed"
                                )
                                return 1

                            if c["transpose"]:
                                print(
                                    f"Cell {frame_idx}.{cell_idx}.[{x}, {y}] is transposed which is not allowed"
                                )
                                return 1

                            map_data.add_data(struct.pack("B", c["index"]))

            # Write empty layers to pad out to 3
            for _ in range(3 - len(tile_layers)):
                with map_data.segment():
                    for y in range(map_height_tiles):
                        for x in range(map_width_tiles):
                            map_data.add_data(struct.pack("B", 0))

        if messages:
            for idx in range(max(messages) + 1):
                with txt_data.segment():
                    if idx not in messages:
                        # Empty segment
                        continue
                    key = f"txt-{idx + 1}"
                    if key not in config["messages"]:
                        print(f"No message defined for {key}")
                        return 1
                    for lineno, line in enumerate(config["messages"][key]):
                        txt_data.add_data(line.encode("utf-8"))
                        if lineno != len(config["messages"][key]) - 1:
                            pad = len(line) % MESSAGE_BOX_WIDTH
                            if pad != 0:
                                pad = MESSAGE_BOX_WIDTH - pad
                                txt_data.add_data((" " * pad).encode("utf-8"))

            txt_data.add_header("B", max(messages) + 1)
        else:
            txt_data.add_header("B", 0)

        map_data.write(out_f)
        txt_data.write(out_f)

    return 0


if __name__ == "__main__":
    sys.exit(main())
