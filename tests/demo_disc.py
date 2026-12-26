"""Writes demo.iso and demo.dol, a GameCube disc of our own: a coloured triangle on blue, drawn sixty times a second.

It shows that a translated game opens its window and draws, where no real disc can go:
  python3 tests/demo_disc.py DIRECTORY
"""

import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from dolphin_semantics import d, spr

CODE, STREAM, FIFO = 0x80003100, 0x80010000, 0x00100000
FIELD = 675_000  # time base ticks in a sixtieth of a second


def bp(register, value):
    return struct.pack(">BI", 0x61, register << 24 | value)


def cp(register, value):
    return struct.pack(">BBI", 0x08, register, value)


def xf(address, *values):
    words = [struct.pack(">f" if isinstance(v, float) else ">I", v) for v in values]
    return struct.pack(">BHH", 0x10, len(words) - 1, address) + b"".join(words)


def frame():
    corners = [
        (0.0, 0.7, 0xFF0000FF),
        (0.7, -0.7, 0x00FF00FF),
        (-0.7, -0.7, 0x0000FFFF),
    ]
    far = float(0xFFFFFF)
    stream = b"".join(
        [
            cp(0x30, 0),
            cp(0x50, 0x2200),  # a vertex: position, then colour
            cp(0x60, 0),
            cp(0x70, 1 << 30 | 5 << 14 | 1 << 13 | 4 << 1 | 1),  # xyz floats, RGBA8
            xf(0x0000, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0),
            xf(0x1008, 1, 1),
            xf(0x100E, 1),  # colour and opacity from the vertex
            xf(0x1010, 1),
            xf(0x1018, 0),
            xf(0x101A, 320.0, -240.0, far, 662.0, 582.0, far),
            xf(0x1020, 1.0, 0.0, 1.0, 0.0, 1.0, 0.0, 1),
            xf(0x103F, 0),
            bp(0x00, 0x000010),
            bp(0x20, 342 << 12 | 342),  # scissor: the whole picture
            bp(0x21, 981 << 12 | 821),
            bp(0x59, 171 << 10 | 171),
            bp(0x28, 0),
            bp(0xC0, 0x08FFFA),  # the vertex's colour, as it is
            bp(0xC1, 0x08FFD0),
            bp(0x40, 0),
            bp(0x41, 0x18),
            bp(0x43, 0),
            bp(0xF3, 0x3F0000),
            struct.pack(">BH", 0x90, len(corners)),
            *(struct.pack(">3fI", px, py, -0.5, color) for px, py, color in corners),
            bp(0x4F, 0xFF20),  # the next picture starts blue
            bp(0x50, 0x4080),
            bp(0x51, 0xFFFFFF),
            bp(0x49, 0),
            bp(0x4A, 479 << 10 | 639),
            bp(0x4B, 0x00200000 >> 5),
            bp(0x4D, 640 * 2 >> 5),
            bp(0x4E, 256),
            bp(0x52, 0x4803),  # to the screen, then clear
        ]
    )
    return stream + bytes(-len(stream) % 32)


def program(words):
    code = []

    def load(register, value):
        code.extend([d(15, register, 0, value >> 16), d(24, register, register, value)])

    def store(opcode, address, value):
        load(3, value)
        load(4, address)
        code.append(d(opcode, 3, 4, 0))

    end = FIFO + 0xFFE0
    for address, value in ((0x0C, FIFO), (0x10, end), (0x14, FIFO)):
        store(36, 0xCC003000 + address, value)
    for address, value in ((0x20, FIFO), (0x24, end), (0x34, FIFO), (0x38, FIFO)):
        store(44, 0xCC000000 + address, value & 0xFFFF)
        store(44, 0xCC000002 + address, value >> 16)
    store(44, 0xCC000002, 0x11)  # the GPU reads what the CPU writes
    load(6, 0xCC008000)
    load(9, FIELD)
    start = len(code)
    load(4, STREAM)
    load(5, words)
    code.append(spr(467, 5, 9))
    code.extend([d(32, 3, 4, 0), d(14, 4, 4, 4), d(36, 3, 6, 0), 0x4200FFF4])
    code.append(spr(371, 7, 268))
    code.extend(
        [
            spr(371, 8, 268),
            31 << 26 | 8 << 21 | 7 << 16 | 8 << 11 | 40 << 1,  # r8 = r8 - r7
            31 << 26 | 8 << 16 | 9 << 11 | 32 << 1,
            0x4180FFF4,  # until a field has passed
        ]
    )
    code.append(18 << 26 | ((start - len(code)) * 4 & 0x03FFFFFC))
    return struct.pack(f">{len(code)}I", *code)


def dol():
    stream = frame()
    code = program(len(stream) // 4)
    code += bytes(-len(code) % 32)
    offsets, addresses, sizes = [0] * 18, [0] * 18, [0] * 18
    offsets[0], addresses[0], sizes[0] = 0x100, CODE, len(code)
    offsets[7], addresses[7], sizes[7] = 0x100 + len(code), STREAM, len(stream)
    header = struct.pack(">57I", *offsets, *addresses, *sizes, 0, 0, CODE)
    return header.ljust(0x100, b"\0") + code + stream


def disc(executable):
    files = struct.pack(">3I", 1 << 24, 0, 1)  # an empty root directory
    at, table = 0x3000, 0x2800
    image = bytearray(at) + executable
    image[0:6] = b"DEME01"
    image[0x1C:0x20] = bytes.fromhex("C2339F3D")
    image[0x20:0x29] = b"Mako demo"
    image[0x420:0x430] = struct.pack(">4I", at, table, len(files), len(files))
    image[table : table + len(files)] = files
    return bytes(image)


if __name__ == "__main__":
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    executable = dol()
    (out / "demo.dol").write_bytes(executable)
    (out / "demo.iso").write_bytes(disc(executable))
