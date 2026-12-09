#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 Abdelkader Boudih <oss@seuros.com>
#
# Command-line behaviour of conn/tools/bake_image.py: one usage text that lists
# every argument, bad input refused with a message (never a traceback), and a
# baked file that holds exactly what it was given. Grid mode only: it needs no
# ImageMagick. BAKE_IMAGE names another baker (the test of the test).

import os
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
BAKER = os.environ.get("BAKE_IMAGE", os.path.join(HERE, "..", "tools", "bake_image.py"))

EXIT_OK = 0
EXIT_FAILED = 1
EXIT_USAGE = 2

TWO_BY_ONE_GRID = ".=none\nR=#ff0000\n---\n.R\n"
SCALE = 2
GRID_WIDTH = 2
GRID_HEIGHT = 1
NO_TRACEBACK = "Traceback"


class BakeImageTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        self.addCleanup(self.dir.cleanup)

    def path(self, name):
        return os.path.join(self.dir.name, name)

    def grid(self, text=TWO_BY_ONE_GRID):
        with open(self.path("in.grid"), "w") as f:
            f.write(text)
        return self.path("in.grid")

    def baked(self):
        with open(self.path("out.c")) as f:
            return f.read()

    def run_baker(self, *args):
        return subprocess.run([sys.executable, "-I", BAKER] + list(args), capture_output=True, text=True)

    def bake_grid(self, text=TWO_BY_ONE_GRID, symbol="mark", note="a test grid", *extra):
        return self.run_baker("grid", self.grid(text), str(SCALE), symbol, self.path("out.c"), note, *extra)

    def test_usage_lists_every_option_in_one_text(self):
        r = self.run_baker("png", "-h")
        for option in ("--crop", "--alpha", "--levels", "--brand"):
            self.assertIn(option, r.stdout)
        r = self.run_baker()
        self.assertEqual(r.returncode, EXIT_USAGE)
        self.assertIn("usage", r.stderr)

    def test_grid_mode_refuses_surplus_arguments(self):
        r = self.bake_grid(TWO_BY_ONE_GRID, "mark", "note", "surplus")
        self.assertEqual(r.returncode, EXIT_USAGE)
        self.assertNotIn(NO_TRACEBACK, r.stderr)

    def test_bakes_the_size_and_header(self):
        r = self.bake_grid()
        self.assertEqual(r.returncode, EXIT_OK, r.stderr)
        text = self.baked()
        self.assertIn("{%d, %d, (const UINT8 *)mark_rle" % (GRID_WIDTH * SCALE, GRID_HEIGHT * SCALE), text)
        self.assertIn("// Source: a test grid\n", text)

    def test_note_with_a_line_break_is_refused(self):
        for note in ("one\ntwo", "one\rtwo"):
            r = self.bake_grid(TWO_BY_ONE_GRID, "mark", note)
            self.assertEqual(r.returncode, EXIT_FAILED)
            self.assertIn("NOTE", r.stderr)
            self.assertFalse(os.path.exists(self.path("out.c")))

    def test_symbol_must_be_a_c_identifier(self):
        for symbol in ("1mark", "a-b", "a b", "", "mark;"):
            r = self.bake_grid(TWO_BY_ONE_GRID, symbol)
            self.assertEqual(r.returncode, EXIT_FAILED, symbol)
            self.assertIn("SYMBOL", r.stderr)

    def test_unknown_palette_key_is_a_clean_message(self):
        r = self.bake_grid(".=none\n---\n.X\n")
        self.assertEqual(r.returncode, EXIT_FAILED)
        self.assertIn("'X'", r.stderr)
        self.assertNotIn(NO_TRACEBACK, r.stderr)

    def test_grid_without_rows_is_a_clean_message(self):
        r = self.bake_grid(".=none\n---\n")
        self.assertEqual(r.returncode, EXIT_FAILED)
        self.assertNotIn(NO_TRACEBACK, r.stderr)

    def test_bad_palette_colour_is_a_clean_message(self):
        r = self.bake_grid(".=none\nR=red\n---\n.R\n")
        self.assertEqual(r.returncode, EXIT_FAILED)
        self.assertNotIn(NO_TRACEBACK, r.stderr)

    def test_brand_header_says_what_the_picture_is(self):
        r = self.bake_grid(TWO_BY_ONE_GRID, "mark", "a test grid", "--brand", "Acme")
        self.assertEqual(r.returncode, EXIT_OK, r.stderr)
        text = self.baked()
        self.assertIn("Acme brand assets, used with permission", text)
        self.assertIn("LicenseRef-Brand-Assets", text)

    def test_plain_header_has_no_brand_line(self):
        r = self.bake_grid()
        self.assertEqual(r.returncode, EXIT_OK, r.stderr)
        text = self.baked()
        self.assertTrue(text.startswith("// SPDX-License-Identifier: GPL-3.0-or-later\n"))
        for word in ("LicenseRef", "permission", "brand"):
            self.assertNotIn(word, text)

    def test_header_text_must_be_one_clean_line(self):
        bad = ("Acme\n#include \"evil.h\"", "Acme\rx", "Acme\x0cx", "Acme\u2028x", "ends in a backslash\\", "")
        for text in bad:
            for args in (("mark", text), ("mark", "ok", "--brand", text)):
                if os.path.exists(self.path("out.c")):
                    os.remove(self.path("out.c"))
                r = self.bake_grid(TWO_BY_ONE_GRID, *args)
                self.assertEqual(r.returncode, EXIT_FAILED, repr(args))
                self.assertFalse(os.path.exists(self.path("out.c")), repr(args))

    def test_unwritable_output_is_a_clean_message(self):
        r = self.run_baker("grid", self.grid(), str(SCALE), "mark", self.path("nodir/out.c"), "a note")
        self.assertEqual(r.returncode, EXIT_FAILED)
        self.assertNotIn(NO_TRACEBACK, r.stderr)

    def test_missing_and_binary_grid_files_are_clean_messages(self):
        r = self.run_baker("grid", self.path("absent.grid"), str(SCALE), "mark", self.path("out.c"), "a note")
        self.assertEqual(r.returncode, EXIT_FAILED)
        self.assertNotIn(NO_TRACEBACK, r.stderr)
        with open(self.path("bin.grid"), "wb") as f:
            f.write(b"\xff\xfe\x00")
        r = self.run_baker("grid", self.path("bin.grid"), str(SCALE), "mark", self.path("out.c"), "a note")
        self.assertEqual(r.returncode, EXIT_FAILED)
        self.assertNotIn(NO_TRACEBACK, r.stderr)

    def test_sizes_and_levels_must_be_positive(self):
        for mode, name, number in (("grid", "SCALE", "0"), ("grid", "SCALE", "-1"), ("png", "HEIGHT", "0")):
            r = self.run_baker(mode, self.grid(), number, "mark", self.path("out.c"), "a note")
            self.assertEqual(r.returncode, EXIT_FAILED, name + number)
            self.assertIn(name, r.stderr)
        r = self.run_baker("png", self.grid(), "8", "mark", self.path("out.c"), "a note", "--levels", "1")
        self.assertEqual(r.returncode, EXIT_FAILED)
        self.assertIn("--levels", r.stderr)

    def test_png_mode_without_imagemagick_is_a_clean_message(self):
        r = subprocess.run([sys.executable, "-I", BAKER, "png", self.grid(), "8", "mark", self.path("out.c"), "a note"],
                           capture_output=True, text=True, env={"PATH": ""})
        self.assertEqual(r.returncode, EXIT_FAILED)
        self.assertIn("magick", r.stderr)
        self.assertNotIn(NO_TRACEBACK, r.stderr)


if __name__ == "__main__":
    unittest.main()
