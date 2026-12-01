"""The game's icon, made by Setup on the player's PC from their own ROMs (nothing here holds any artwork).

The new game is run once, headless, with FATFURWA_DUMP_ART set: at start-up it builds the fighters' select-screen
pictures from the sprite ROMs (menu_art.cpp, for the pause menu) and saves them as BMPs. Terry Bogard's
(picture_06.bmp) is cut to his head and cap, set on a dark square with rounded corners and made into the icon
of the game (its exe, and so its shortcuts). Plain Python only: Setup's trimmed Python has no imaging library.
(From ReSho 64's rom_art.py, which does the same with its title logo.)

    rom_art.py <picture_06.bmp> <out.ico>      (for trying it by hand)
"""
import struct
import sys
import zlib

ICON_SIZES = (256, 48, 32, 24, 16)
PICTURE = "picture_06.bmp"           # Terry Bogard
# Terry's picture (254x284 after menu_art.cpp trims the empty border): his head and cap are in this square,
# from a little above the cap down to his shoulders.
HEAD = (80, -4, 128)                 # x, y, side
BACK = (16, 16, 20)                  # the tile's colour, under the see-through parts


def read_bmp(path):
    """(width, height, rows of (r, g, b, a) tuples, top row first) of a 24- or 32-bit BMP."""
    d = open(path, "rb").read()
    if d[:2] != b"BM":
        raise ValueError("not a BMP")
    off = struct.unpack_from("<I", d, 10)[0]
    w, h = struct.unpack_from("<ii", d, 18)
    bpp = struct.unpack_from("<H", d, 28)[0]
    if bpp not in (24, 32):
        raise ValueError("BMP is %d-bit" % bpp)
    step = bpp // 8
    stride = (w * step + 3) & ~3
    rows = []
    for y in range(abs(h)):
        src = y if h < 0 else abs(h) - 1 - y
        base = off + src * stride
        rows.append([(d[base + x * step + 2], d[base + x * step + 1], d[base + x * step],
                      d[base + x * step + 3] if step == 4 else 255) for x in range(w)])
    return w, abs(h), rows


def resize(rows, n):
    """Square picture -> n x n, averaging the source pixels under each new one (shrinking), or the nearest
    source pixels' average (growing)."""
    src = len(rows)
    out = []
    for oy in range(n):
        y0, y1 = oy * src // n, max(oy * src // n + 1, (oy + 1) * src // n)
        line = []
        for ox in range(n):
            x0, x1 = ox * src // n, max(ox * src // n + 1, (ox + 1) * src // n)
            r = g = b = 0
            for yy in range(y0, y1):
                row = rows[yy]
                for xx in range(x0, x1):
                    p = row[xx]
                    r += p[0]; g += p[1]; b += p[2]
            c = (y1 - y0) * (x1 - x0)
            line.append((r // c, g // c, b // c))
        out.append(line)
    return out


def png_bytes(rows):
    """An RGBA PNG of the picture, with its corners rounded off (the icon's shape)."""
    n = len(rows)
    rad = max(2, n * 3 // 16)
    raw = bytearray()
    for y, row in enumerate(rows):
        raw.append(0)
        for x, (r, g, b) in enumerate(row):
            a = 255
            cx = rad - x if x < rad else x - (n - 1 - rad) if x > n - 1 - rad else 0
            cy = rad - y if y < rad else y - (n - 1 - rad) if y > n - 1 - rad else 0
            if cx > 0 and cy > 0:
                dist = (cx * cx + cy * cy) ** 0.5
                a = 0 if dist > rad + 0.5 else 255 if dist < rad - 0.5 else int(255 * (rad + 0.5 - dist))
            raw += bytes((r, g, b, a))

    def chunk(t, data):
        return struct.pack(">I", len(data)) + t + data + struct.pack(">I", zlib.crc32(t + data) & 0xFFFFFFFF)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", n, n, 8, 6, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))


def write_ico(pictures, path):
    """pictures: {size: PNG bytes}. Windows Vista and later read PNG images inside an .ico."""
    sizes = sorted(pictures, reverse=True)
    head = struct.pack("<HHH", 0, 1, len(sizes))
    off = 6 + 16 * len(sizes)
    entries, data = b"", b""
    for s in sizes:
        png = pictures[s]
        entries += struct.pack("<BBBBHHII", s % 256, s % 256, 0, 0, 1, 32, len(png), off + len(data))
        data += png
    with open(path, "wb") as f:
        f.write(head + entries + data)


def icon_from_art(picture_bmp, ico_path):
    w, h, rows = read_bmp(picture_bmp)
    x0, y0, side = HEAD
    if w < x0 + side or h < y0 + side:
        raise ValueError("Terry's picture is %dx%d" % (w, h))
    square = []
    for y in range(y0, y0 + side):
        line = []
        for x in range(x0, x0 + side):
            r, g, b, a = rows[y][x] if 0 <= y < h else (0, 0, 0, 0)
            line.append(tuple((c * a + k * (255 - a)) // 255 for c, k in zip((r, g, b), BACK)))
        square.append(line)
    # the cap: a good part of the top third is its red and white (a wrong picture or crop is not)
    capish = sum(1 for line in square[:side // 3] for (r, g, b) in line
                 if (r > 150 and g < 90 and b < 90) or min(r, g, b) > 200)
    if capish < side * side // 30:
        raise ValueError("no cap in Terry's picture (%d pixels)" % capish)
    big = resize(square, 256)
    pictures = {256: png_bytes(big)}
    for n in ICON_SIZES[1:]:
        pictures[n] = png_bytes(resize(big, n))
    write_ico(pictures, ico_path)


if __name__ == "__main__":
    icon_from_art(sys.argv[1], sys.argv[2])
    print("wrote", sys.argv[2])
