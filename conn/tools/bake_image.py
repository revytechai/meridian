#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
#
# Conn image baker. Writes a ConnImage as a C source file: run-length RGBA
# records of CONN_IMAGE_RECORD bytes (run, r, g, b, a), see core/conn_core.h,
# held in one string literal. Offline only: the firmware never reads a PNG.
# Run it with -h for the arguments.

import argparse
import re
import subprocess
import sys

DESCRIPTION = """Bake a picture into a ConnImage C source file.

  png   scale a PNG to HEIGHT pixels high with ImageMagick.
  grid  a character-grid mark (conn/art/marks/*.grid: "key=#rrggbb" lines,
        "---", then rows of keys), every pixel repeated SCALE x SCALE times.

NOTE is written into the file header as the source of the picture."""

BYTES_PER_PIXEL = 4
BYTES_PER_LINE = 20
MAX_RUN = 255
NO_INK = "none"
ALPHA_OPAQUE = 255
RGBA_TRANSPARENT = (0, 0, 0, 0)
MIN_LEVELS = 2
HEX_COLOUR = re.compile(r"#[0-9A-Fa-f]{6}\Z")
C_IDENTIFIER = re.compile(r"[A-Za-z_]\w*\Z", re.ASCII)
SPLICE = "\\"
NUMBER_NAMES = {"png": "HEIGHT", "grid": "SCALE"}

EXIT_OK = 0
EXIT_FAILED = 1

GPL_HEADER = ("// SPDX-License-Identifier: GPL-3.0-or-later\n"
              "// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>\n")
BRAND_HEADER = ("// SPDX-License-Identifier: GPL-3.0-or-later AND LicenseRef-Brand-Assets\n"
                "// SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>\n"
                "// SPDX-FileCopyrightText: %(brand)s brand assets, used with permission\n"
                "//\n"
                "// The picture in this file is %(brand)s artwork, used with the permission of its\n"
                "// owner and not covered by the GPL; the code around it is generated.\n")


class BakeError(Exception):
    pass


def raster_png(src, height, crop, alpha, levels):
    cmd = ["magick", src]
    if crop:
        cmd += ["-crop", crop, "+repage"]
    if alpha:
        cmd += ["-channel", "A", "-level", alpha, "+channel"]
    cmd += ["-resize", "x%d" % height]
    if levels:
        cmd += ["-posterize", str(levels)]
    try:
        geometry = subprocess.run(cmd + ["-format", "%w %h", "info:"],
                                  check=True, capture_output=True).stdout.split()
        raw = subprocess.run(cmd + ["-depth", "8", "rgba:-"], check=True, capture_output=True).stdout
    except FileNotFoundError:
        raise BakeError("magick (ImageMagick) not found")
    except subprocess.CalledProcessError as err:
        raise BakeError("magick failed on %s: %s" % (src, err.stderr.decode(errors="replace").strip()))
    return int(geometry[0]), int(geometry[1]), raw


def parse_grid(src):
    palette, rows, in_rows = {}, [], False
    try:
        with open(src, encoding="utf-8") as f:
            text = f.read()
    except OSError as err:
        raise BakeError("%s: %s" % (src, err.strerror))
    except UnicodeDecodeError:
        raise BakeError("%s: not UTF-8 text" % src)
    for n, line in enumerate(text.splitlines(), 1):
        if line.startswith("#") or not line.strip():
            continue
        if line == "---":
            in_rows = True
        elif in_rows:
            rows.append(line)
        elif "=" in line:
            key, value = line.split("=", 1)
            palette[key] = value
        else:
            raise BakeError("%s:%d: expected key=#rrggbb, got %r" % (src, n, line))
    if not rows:
        raise BakeError("%s: no pixel rows after the --- line" % src)
    return palette, rows


def rgba_of(value, src):
    if value == NO_INK:
        return RGBA_TRANSPARENT
    if not HEX_COLOUR.match(value):
        raise BakeError("%s: palette colour %r is neither %s nor #rrggbb" % (src, value, NO_INK))
    return (int(value[1:3], 16), int(value[3:5], 16), int(value[5:7], 16), ALPHA_OPAQUE)


def raster_grid(src, scale):
    palette, rows = parse_grid(src)
    width = len(rows[0])
    out = bytearray()
    for n, row in enumerate(rows, 1):
        if len(row) != width:
            raise BakeError("%s: row %d is %d wide, the first row is %d" % (src, n, len(row), width))
        for key in row:
            if key not in palette:
                raise BakeError("%s: row %d uses key %r, which the palette does not define" % (src, n, key))
        line = b"".join(bytes(rgba_of(palette[key], src)) * scale for key in row)
        out += line * scale
    return width * scale, len(rows) * scale, bytes(out)


def records(raw):
    out, i = [], 0
    while i < len(raw):
        pixel = raw[i:i + BYTES_PER_PIXEL]
        run = 1
        while (run < MAX_RUN and i + (run + 1) * BYTES_PER_PIXEL <= len(raw)
               and raw[i + run * BYTES_PER_PIXEL:i + (run + 1) * BYTES_PER_PIXEL] == pixel):
            run += 1
        out.extend([run] + list(pixel))
        i += run * BYTES_PER_PIXEL
    return out


def check_line(name, value):
    """A string that goes into a // comment: one printable line that does not end in a backslash."""
    if not value or not value.isprintable():
        raise BakeError("%s must be one printable line: a line break would end the // comment it is written into" % name)
    if value.endswith(SPLICE):
        raise BakeError("%s must not end in a backslash: it would splice the next line into the // comment" % name)


def check_args(args):
    check_line("NOTE", args.note)
    if args.brand is not None:
        check_line("--brand", args.brand)
    if not C_IDENTIFIER.match(args.symbol):
        raise BakeError("SYMBOL %r is not a C identifier" % args.symbol)
    if args.number < 1:
        raise BakeError("%s must be at least 1" % NUMBER_NAMES[args.mode])
    if args.mode == "png" and args.levels is not None and args.levels < MIN_LEVELS:
        raise BakeError("--levels must be at least %d" % MIN_LEVELS)


def write_source(args, w, h, recs):
    escaped = ["\\%03o" % v for v in recs]
    lines = ["".join(escaped[i:i + BYTES_PER_LINE]) for i in range(0, len(escaped), BYTES_PER_LINE)]
    header = BRAND_HEADER % {"brand": args.brand} if args.brand is not None else GPL_HEADER
    text = (header + "//\n// Generated by conn/tools/bake_image.py -- do not edit by hand.\n"
            + "// Source: %s\n\n" % args.note
            + '#include "conn_core.h"\n\n'
            + "static const char %s_rle[] =\n\"" % args.symbol
            + "\\\n".join(lines) + "\";\n\n"
            + "const ConnImage %s = {%d, %d, (const UINT8 *)%s_rle, %d};\n" % (args.symbol, w, h, args.symbol, len(recs)))
    try:
        with open(args.out, "w") as f:
            f.write(text)
    except OSError as err:
        raise BakeError("%s: %s" % (args.out, err.strerror))


def parser():
    ap = argparse.ArgumentParser(prog="bake_image.py", description=DESCRIPTION,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="mode", required=True)
    for mode, source, number in (("png", "SRC.png", "HEIGHT"), ("grid", "SRC.grid", "SCALE")):
        p = sub.add_parser(mode, formatter_class=argparse.RawDescriptionHelpFormatter)
        p.add_argument("src", metavar=source)
        p.add_argument("number", metavar=number, type=int)
        p.add_argument("symbol", metavar="SYMBOL", help="the C name of the ConnImage")
        p.add_argument("out", metavar="OUT.c")
        p.add_argument("note", metavar="NOTE", help="one line: where the picture comes from")
        p.add_argument("--brand", metavar="NAME",
                       help="the picture is NAME brand artwork used with permission: the header says so")
        if mode == "png":
            p.add_argument("--crop", metavar="WxH+X+Y", help="ImageMagick crop geometry, applied first")
            p.add_argument("--alpha", metavar="RANGE",
                           help="ImageMagick -level range for the alpha channel, such as 70%%,100%%: clears a faint halo")
            p.add_argument("--levels", metavar="N", type=int,
                           help="posterize every channel (alpha too) to N levels, so runs get longer")
    return ap


def main(argv):
    args = parser().parse_args(argv[1:])
    try:
        check_args(args)
        if args.mode == "png":
            w, h, raw = raster_png(args.src, args.number, args.crop, args.alpha, args.levels)
        else:
            w, h, raw = raster_grid(args.src, args.number)
        if len(raw) != w * h * BYTES_PER_PIXEL:
            raise BakeError("unexpected raw size %d for %dx%d" % (len(raw), w, h))
        write_source(args, w, h, records(raw))
    except BakeError as err:
        sys.stderr.write("bake_image.py: %s\n" % err)
        return EXIT_FAILED
    sys.stdout.write("%s: %dx%d\n" % (args.out, w, h))
    return EXIT_OK


if __name__ == "__main__":
    sys.exit(main(sys.argv))
