"""Writes demo.iso and demo.dol, a GameCube disc of our own: one still picture, each square an effect a real game broke.

A square has a colour of its own when the engine is right, and turns to WRONG or stays empty when it is not:
tests/show_demo.py plays the disc and looks for them. No real disc can go where these tests run (GitHub).
  python3 tests/demo_disc.py DIRECTORY
"""

import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from dolphin_semantics import d, spr, x

CODE, DATA, FIFO = 0x80003100, 0x80010000, 0x00100000
FIELD = 675_000  # time base ticks in a sixtieth of a second
FAR = float(0xFFFFFF)

INVERT = CODE + 4  # a function of the executable: inverts r3
MODULE_LIST = 0x800030C8  # where the SDK's linker keeps it

WRONG = (255, 0, 255)
SQUARES = {
    # Gauntlet's movies; the new colour comes from a module, like The Wind Waker's
    "a texture changed in memory is read again": (0, 255, 255),
    "a draw without an alpha test": (255, 255, 0),  # kept the previous draw's
    "more than 20 palettes": (255, 128, 0),  # Gauntlet, The Wind Waker
    "a depth texture": (0, 255, 128),  # Double Dash
    "a coplanar draw": (128, 128, 255),  # Mario Power Tennis
    "vertices of index 0xFFFF": (255, 128, 128),  # Mario Power Tennis
    "missing texture coordinates": (128, 255, 0),  # Harry Potter
    "lines 480 to 528": (0, 128, 255),  # European games
    "a copy ending between two pixels": (255, 255, 128),  # Twilight Princess
    "a scissor in a wide picture": (0, 96, 0),  # The Wind Waker's breath gauge
    "commands written before the GPU reads them": (128, 0, 0),  # Harry Potter
    "edges on the centers of pixels": (208, 208, 208),  # Pokemon XD, 1.5 times larger
    "an interface seen by a mirrored camera": (176, 0, 176),  # Pokemon XD
}


def bp(register, value):
    return struct.pack(">BI", 0x61, register << 24 | value)


def cp(register, value):
    return struct.pack(">BBI", 0x08, register, value)


def xf(address, *values):
    words = [struct.pack(">f" if isinstance(v, float) else ">I", v) for v in values]
    return struct.pack(">BHH", 0x10, len(words) - 1, address) + b"".join(words)


class Data:
    """What the disc loads at DATA, each part on a cache line."""

    def __init__(self):
        self.bytes = b""

    def place(self, content):
        address = DATA + len(self.bytes)
        self.bytes += content + bytes(-len(content) % 32)
        return address


def rgb565(colour):
    r, g, b = colour
    return r >> 3 << 11 | g >> 2 << 5 | b >> 3


CHANGED = rgb565(next(iter(SQUARES.values()))) * 0x10001


def texture(address, form=4, size=4, place=0):  # RGB565
    return b"".join(
        [
            bp(0x80 + place, 0),
            bp(0x84 + place, 0),
            bp(0x88 + place, form << 20 | (size - 1) << 10 | size - 1),
            bp(0x8C + place, 0x0D8000 + 0x100 * place),
            bp(0x90 + place, 0x0DC000 + 0x100 * place),
            bp(0x94 + place, (address & 0x1FFFFFF) >> 5),
            bp(0x30, size - 1),
            bp(0x31, size - 1),
        ]
    )


def area(x, y, width, height):
    """Draws go to this part of the picture, with nothing left of the state before."""
    centre = 342.0 + x + width / 2, 342.0 + y + height / 2
    return b"".join(
        [
            xf(0x101A, width / 2, -height / 2, FAR, *centre, FAR),
            bp(0x28, 0),
            bp(0x40, 0),  # no depth test
            bp(0x41, 0x18),
            bp(0xF3, 0x3F0000),  # no alpha test
            bp(0xF5, 0),
            state(),
        ]
    )


def state(textured=False, coordinates=None, mode=0, place=0):
    """The colour is the vertex's or the texture's; `coordinates`: whether vertices hold some."""
    coordinates = textured if coordinates is None else coordinates
    return b"".join(
        [
            cp(0x50, 0x2200),  # a vertex: position, colour, texture coordinates
            cp(0x60, coordinates),
            xf(0x1008, 0x10 * coordinates + 1),
            xf(0x103F, int(textured)),
            bp(0x00, mode | 0x10 | textured),
            bp(0x28, (0x40 | place) * textured),
            bp(0xC0, 0x08FFF8 if textured else 0x08FFFA),
            bp(0xC1, 0x08FFC0 if textured else 0x08FFD0),
        ]
    )


CORNERS = [(-0.9, 0.9), (0.9, 0.9), (0.9, -0.9), (-0.9, -0.9)]


def quad(colour, z=-0.5, alpha=255, coordinates=False):
    vertices = b"".join(
        struct.pack(">3f4B", x, y, z, *colour, alpha)
        + (struct.pack(">2f", x > 0, y < 0) if coordinates else b"")
        for x, y in CORNERS
    )
    return struct.pack(">BH", 0x80, 4) + vertices


def triangle():
    corners = [
        (0.0, 0.7, 0xFF0000FF),
        (0.7, -0.7, 0x00FF00FF),
        (-0.7, -0.7, 0x0000FFFF),
    ]
    return struct.pack(">BH", 0x90, 3) + b"".join(
        struct.pack(">3fI", x, y, -0.5, colour) for x, y, colour in corners
    )


def alpha_test(right, data):
    return b"".join(
        [
            bp(0xF3, 7 << 19 | 4 << 16 | 0x80),  # above 128 only
            quad(WRONG),
            bp(0xF3, 0x3F0000),
            quad(right, alpha=0),
        ]
    )


def palettes(right, data):
    texels = data.place(b"\x11" * 32)  # C4: colour 1 everywhere
    first = 0x200  # in texture memory
    loads = []
    for n in [23, *range(23)]:  # the one drawn with goes first: no other may replace it
        colour = rgb565(right if n == 23 else WRONG)
        address = data.place(struct.pack(">16H", *[colour] * 16))
        # The bit above is where a Wii has more memory: the GameCube ignores it.
        source = 0x10000000 | address & 0x1FFFFFF
        loads += [bp(0x64, source >> 5), bp(0x65, 1 << 10 | first + n)]
    return b"".join(
        [
            *loads,
            state(textured=True),
            texture(texels, form=8, size=8),
            bp(0x98, 1 << 10 | first + 23),  # RGB565
            quad(WRONG, coordinates=True),
        ]
    )


def depth_texture(right, data):
    far = data.place(b"\xff" * 64)  # RGBA8
    return b"".join(
        [
            bp(0x40, 0x1F),  # always drawn, depth written
            quad(WRONG, z=-0.9),
            state(textured=True),
            texture(far, form=6),
            bp(0x41, 0),  # depth only
            bp(0xF4, 0),
            bp(0xF5, 2 << 2 | 2),  # the texel replaces the depth, 24 bits
            quad(WRONG, z=-0.95, coordinates=True),
            bp(0xF5, 0),
            bp(0x41, 0x18),
            state(),
            bp(0x40, 0x17),  # if not behind
            quad(right),
        ]
    )


def coplanar(right, data):
    return b"".join(
        [
            bp(0x40, 0x1F),
            quad(WRONG),
            state(mode=3 << 14),  # an invisible reference, in front
            quad(WRONG, z=-0.7),
            state(mode=1 << 19),  # takes its depth
            bp(0x40, 0x17),
            quad(right, z=-0.3),
        ]
    )


def skipped_vertices(right, data):
    corners = data.place(b"".join(struct.pack(">3f", x, y, -0.5) for x, y in CORNERS))
    indices = [0xFFFF, 0, 1, 2, 2, 3, 0]
    return b"".join(
        [
            quad(WRONG),
            cp(0x50, 0x2600),  # positions by 16-bit index
            cp(0xA0, corners & 0x1FFFFFF),
            cp(0xB0, 12),
            struct.pack(">B", 0x48),
            struct.pack(">BH", 0x90, len(indices)),
            *(struct.pack(">H4B", i, *right, 255) for i in indices),
        ]
    )


def missing_coordinates(right, data):
    texels = [right] + [WRONG] * 15  # read as zero: the first one
    address = data.place(struct.pack(">16H", *map(rgb565, texels)))
    return state(textured=True, coordinates=False) + texture(address) + quad(WRONG)


def copied(right, data):
    size = 18  # to line 500: between two pixels in a window of 480 or 960 lines
    copy = data.place(bytes(5 * 5 * 32))
    return b"".join(
        [
            area(480, 480, 160, 48),
            quad(WRONG),
            area(490, 481, 20, 20),
            quad(right),  # only this may be copied
            bp(0x49, 482 << 10 | 491),
            bp(0x4A, (size - 1) << 10 | size - 1),
            bp(0x4B, (copy & 0x1FFFFFF) >> 5),
            bp(0x4D, 5),
            bp(0x52, 0x40),  # to a texture, RGB565
            area(480, 480, 160, 48),
            state(textured=True),
            texture(copy, size=size),
            quad(WRONG, coordinates=True),
        ]
    )


def moved_scissor(right):
    """At the right of a 2D view of the whole width: a wide picture moves it further right than its own width."""
    left, width = 432, 16
    corners = [(left, 484), (left + width, 484), (left + width, 520), (left, 520)]
    return b"".join(
        [
            area(0, 0, 640, 528),
            bp(0x20, 342 + left << 12 | 342),
            bp(0x21, 341 + left + width << 12 | 869),
            struct.pack(">BH", 0x80, 4),
            *(
                struct.pack(">3f4B", x / 320 - 1, 1 - y / 264, -0.5, *right, 255)
                for x, y in corners
            ),
            bp(0x20, 342 << 12 | 342),
            bp(0x21, 981 << 12 | 869),
        ]
    )


def mirrored(right):
    """By the right edge, where a wide picture keeps it; what covers its place in a mere 3D scene is drawn over it."""
    corners = [(600, 2), (630, 2), (630, 10), (600, 10)]
    return b"".join(
        [
            area(0, 0, 640, 528),
            xf(0x1020, -1.0, 0.0, 1.0, 0.0, 0.0, -0.5, 0),
            struct.pack(">BH", 0x80, 4),
            *(
                struct.pack(">3f4B", 1 - x / 320, 1 - y / 264, -1.0, *right, 255)
                for x, y in corners
            ),
            xf(0x1020, 1.0, 0.0, 1.0, 0.0, 0.0, -0.5, 0),  # a scene
            area(520, 0, 40, 12) + quad((32, 64, 128), z=-1.0),
            xf(0x1020, 1.0, 0.0, 1.0, 0.0, 1.0, 0.0, 1),
        ]
    )


def stacked(right, data):
    """Strips whose edges, 1.5 times larger, land on centers of pixels, and whose texture is wrong just past them."""
    texels = [WRONG] * 4 + [right] * 8 + [WRONG] * 4
    strips = []
    for y in range(485, 519, 2):
        corners = [
            (392, y, 0.75),
            (424, y, 0.75),
            (424, y + 2, 0.25),
            (392, y + 2, 0.25),
        ]
        strips.append(struct.pack(">BH", 0x80, 4))
        strips += [
            struct.pack(">3f4B2f", x / 320 - 1, 1 - y / 264, -0.5, *WRONG, 255, 0.5, t)
            for x, y, t in corners
        ]
    address = data.place(struct.pack(">16H", *map(rgb565, texels)))
    setup = area(0, 0, 640, 528) + state(textured=True) + texture(address)
    return setup + b"".join(strips)


def pictures(data):
    """The commands of the first picture, those of all the others, and the texture that changes between them."""
    _, alpha, many, depth, plane, skipped, missing, *others = SQUARES.values()
    lines, copy, cut, ahead, edges, interface = others
    texels = data.place(struct.pack(">16H", *[rgb565(WRONG)] * 16))
    start = [
        cp(0x30, 60 << 6),
        cp(
            0x70, 1 << 30 | 4 << 22 | 1 << 21 | 5 << 14 | 1 << 13 | 4 << 1 | 1
        ),  # floats, RGBA8
        xf(0x0000, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0),
        xf(0x00F0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0),
        xf(0x100E, 1),  # colour and opacity from the vertex
        xf(0x1010, 1),
        xf(0x1012, 0),
        xf(0x1018, 60 << 6),
        xf(0x1020, 1.0, 0.0, 1.0, 0.0, 1.0, 0.0, 1),
        xf(0x1040, 5 << 7),  # texture coordinates from the vertex
        bp(0x20, 342 << 12 | 342),  # scissor: the whole picture
        bp(0x21, 981 << 12 | 869),
        bp(0x59, 171 << 10 | 171),
        bp(0x43, 0),
    ]
    end = [
        bp(0x4F, 0xFF20),  # the next picture starts blue
        bp(0x50, 0x4080),
        bp(0x51, 0xFFFFFF),
        bp(0x49, 0),
        bp(0x4A, 527 << 10 | 639),
        bp(0x4B, 0x00200000 >> 5),
        bp(0x4D, 640 * 2 >> 5),
        bp(0x4E, 256),
        bp(0x40, 0x1F),  # the depth is cleared too
        bp(0x52, 0x4803),  # to the screen, then clear
    ]
    changing = area(480, 240, 160, 240) + state(textured=True, place=1)
    changing += quad(WRONG, coordinates=True)
    first = [*start, texture(texels, place=1), changing, *end]
    others = [
        *start,
        area(0, 0, 160, 240) + triangle(),
        area(160, 0, 160, 240) + alpha_test(alpha, data),
        area(320, 0, 160, 240) + palettes(many, data),
        area(480, 0, 160, 240) + depth_texture(depth, data),
        area(0, 240, 160, 240) + coplanar(plane, data),
        area(160, 240, 160, 240) + skipped_vertices(skipped, data),
        area(320, 240, 160, 240) + missing_coordinates(missing, data),
        bp(0x66, 0x1000),  # the texture is not set again
        bp(0x66, 0x1100),
        changing,
        area(0, 480, 480, 48) + quad(lines),
        copied(copy, data),
        moved_scissor(cut),
        stacked(edges, data),
        mirrored(interface),
        *end,
    ]
    ready = [area(456, 480, 32, 48), quad(ahead)]  # where nothing else draws
    parts = [b"".join(p) for p in (first, others, ready)]
    streams = [(data.place(p), (len(p) + 31) // 32 * 8) for p in parts]
    return *streams, texels


def module(colour):
    """A relocatable module (.rel) whose only function returns `colour`; and where its code and its data start."""
    header, sections, code, constant = 0x4C, 0x4C, 0x60, 0x80
    instructions = [
        spr(339, 12, 8),  # keeps the return address
        d(15, 4, 0, 0),  # r4 = high half of the constant's address
        d(32, 3, 4, 0),  # r3 = the constant, at its low half
        0x48000001,  # calls INVERT
        spr(467, 12, 8),
        0x4E800020,
    ]
    relocations = [  # distance from the previous one, type, section, offset
        (0, 202, 0, 0),  # in section 0:
        (6, 6, 1, 0),
        (4, 4, 1, 0),
        (0, 203, 0, 0),
    ]
    calls = [(0, 202, 0, 0), (12, 10, 0, INVERT), (0, 203, 0, 0)]
    imports = 0xA0
    tables = imports + 16
    image = struct.pack(">12I", 1, 0, 0, 2, sections, 0, 0, 3, 0, 0, imports, 16)
    image = image.ljust(header, b"\0")
    image += struct.pack(">4I", code | 1, 4 * len(instructions), constant, 4)
    image = image.ljust(code, b"\0") + struct.pack(">6I", *instructions)
    image = image.ljust(constant, b"\0") + struct.pack(">I", colour ^ 0xFFFFFFFF)
    image = image.ljust(imports, b"\0")
    image += struct.pack(">4I", 1, tables, 0, tables + 8 * len(relocations))
    for entry in relocations + calls:
        image += struct.pack(">HBBI", *entry)
    return image, code, constant


def linked(colour, base):
    """The same as a game leaves it in memory once it has loaded it at `base`."""
    image, code, constant = module(colour)
    image, data = bytearray(image), base + constant
    struct.pack_into(">I", image, 0x10, base + 0x4C)
    struct.pack_into(">I", image, 0x4C, base + code | 1)
    struct.pack_into(">I", image, 0x54, data)
    struct.pack_into(">H", image, code + 6, data + 0x8000 >> 16)
    struct.pack_into(">H", image, code + 10, data & 0xFFFF)
    branch = 0x48000001 | (INVERT - (base + code + 12)) & 0x03FFFFFC
    struct.pack_into(">I", image, code + 12, branch)
    return bytes(image), base + code


def program(first, others, ready, texels, loaded, function):
    code = [0x4800000C, x(31, 3, 3, 3, 124), 0x4E800020]  # INVERT, and over it

    def load(register, value):
        code.extend([d(15, register, 0, value >> 16), d(24, register, register, value)])

    def store(opcode, address, value):
        load(3, value)
        load(4, address)
        code.append(d(opcode, 3, 4, 0))

    def show(stream, words):
        load(4, stream)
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

    def read_from(base, end, start, write):
        """The GPU takes its commands there, whoever wrote them."""
        store(44, 0xCC000002, 0)
        for address, value in (
            (0x20, base),
            (0x24, end),
            (0x30, write - start),
            (0x34, write),
            (0x38, start),
        ):
            store(44, 0xCC000000 + address, value & 0xFFFF)
            store(44, 0xCC000002 + address, value >> 16)

    end = FIFO + 0xFFE0
    for address, value in ((0x0C, FIFO), (0x10, end), (0x14, FIFO)):
        store(36, 0xCC003000 + address, value)
    read_from(FIFO, end, FIFO, FIFO)
    store(44, 0xCC000002, 0x11)  # the GPU reads what the CPU writes
    load(6, 0xCC008000)
    load(9, FIELD)
    show(*first)
    store(36, MODULE_LIST, loaded)
    load(4, function)
    code.append(x(31, 0, 0, 4, 982))  # icbi: the module is ready
    code.extend([spr(467, 4, 9), 0x4E800421])  # calls it
    for word in range(8):
        load(4, (texels | 0xC0000000) + 4 * word)  # past the CPU's cache
        code.append(d(36, 3, 4, 0))
    start = len(code)
    ready, words = ready
    read_from(ready, ready + 4 * words, ready, ready + 4 * words)
    store(44, 0xCC000002, 0x01)
    read_from(FIFO, end, FIFO, FIFO)
    store(36, 0xCC003014, FIFO)
    store(44, 0xCC000002, 0x11)
    show(*others)
    code.append(18 << 26 | ((start - len(code)) * 4 & 0x03FFFFFC))
    return struct.pack(f">{len(code)}I", *code)


def dol():
    data = Data()
    parts = pictures(data)
    loaded = data.place(module(CHANGED)[0])
    image, function = linked(CHANGED, loaded)
    at = loaded - DATA
    data.bytes = data.bytes[:at] + image + data.bytes[at + len(image) :]
    code = program(*parts, loaded, function)
    code += bytes(-len(code) % 32)
    offsets, addresses, sizes = [0] * 18, [0] * 18, [0] * 18
    offsets[0], addresses[0], sizes[0] = 0x100, CODE, len(code)
    offsets[7], addresses[7], sizes[7] = 0x100 + len(code), DATA, len(data.bytes)
    header = struct.pack(">57I", *offsets, *addresses, *sizes, 0, 0, CODE)
    return header.ljust(0x100, b"\0") + code + data.bytes


def disc(executable):
    at, table = 0x3000, 0x2800
    rel = module(CHANGED)[0]
    end = at + (len(executable) + 31) // 32 * 32
    files = struct.pack(">6I", 1 << 24, 0, 2, 0, end, len(rel)) + b"shown.rel\0"
    image = bytearray(at) + executable.ljust(end - at, b"\0") + rel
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
