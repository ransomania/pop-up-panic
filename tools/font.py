#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""src/font.h from Liberation Serif Bold (SIL OFL 1.1), which has the widths and the shapes of Times New Roman (and a few big letters from the regular one).
  python3 tools/font.py [LiberationSerif-Bold.ttf]      (only when the letters change: font.h is kept in the repository)"""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
TTF = sys.argv[1] if len(sys.argv) > 1 else "/usr/share/fonts/truetype/liberation/LiberationSerif-Bold.ttf"
CHARS, MORE, BIG = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!?.,'-+%&:", "{}^hybvrxf", "PANIC!0123456789OU-"
THIN = "1234.PANIC!Himfbot-' "                                       # the countdown and what it ends in, and FM-Bot's words: not bold
NOTICE = ["Your PC has been", "destroyed.", "Turn the FM-1", "off and on."]   # the message, in Carlito: the shapes of Calibri
CAL = "".join(sorted(set("".join(NOTICE))))
def glyphs(chars, size, up, rows, ttf=TTF):
    f = ImageFont.truetype(ttf, size); out = []
    for c in chars:
        im = Image.new("1", (48, rows)); d = ImageDraw.Draw(im); d.fontmode = "1"
        left = min(0, f.getbbox(c, anchor="ls")[0]); d.text((-left, up), c, font=f, fill=1, anchor="ls")
        box = im.getbbox(); w = max(round(f.getlength(c)) - left, box[2] + 1 if box else 0); assert w <= 32, (c, w)
        out.append((w, [sum((im.getpixel((x, y)) > 0) << 31 - x for x in range(32)) for y in range(rows)]))
    return out
def table(name, rows, g): return f"static const struct {{ uint8_t w; uint32_t r[{rows}]; }} {name}[{len(g)}] = {{\n" + "".join("    {%d, {%s}},\n" % (w, ",".join(f"0x{v:x}" for v in r)) for w, r in g) + "};\n"
q = lambda s: s.replace("\\", "\\\\").replace('"', '\\"')
Path(__file__).resolve().parent.parent.joinpath("src/font.h").write_text(f"""/* SPDX-License-Identifier: OFL-1.1
 * Made by tools/font.py from Liberation Serif Bold, (c) 2012 Red Hat, Inc., SIL Open Font License 1.1: one pixel a dot.
 * w: how far to the next letter. r: the rows from the top, the highest bit is the left dot. */
#define CHARS "{q(CHARS)}"
#define MORE "{q(MORE)}"                                       /* after those: only for the key codes, not for naming */
#define BIGS "{q(BIG)}"
#define THINS "{q(THIN)}"                                            /* these from Liberation Serif, the same but not bold */
#define CALS "{q(CAL)}"                                         /* these from Carlito, (c) 2010-2013 tyPoland Lukasz Dziedzic, SIL OFL 1.1 */
static const char *const NOTICE[{len(NOTICE)}] = {{{", ".join(f'"{q(l)}"' for l in NOTICE)}}};
#define ROWS 17
#define CALROWS 34
#define BIGROWS 30
""" + table("FONT", 17, glyphs(CHARS + MORE, 16, 13, 17)) + table("BIGFONT", 30, glyphs(BIG, 34, 26, 30)) + table("THINFONT", 30, glyphs(THIN, 34, 26, 30, TTF.replace("-Bold", "-Regular"))) + table("CALFONT", 34, glyphs(CAL, 31, 25, 34, "/usr/share/fonts/truetype/crosextra/Carlito-Regular.ttf")))
