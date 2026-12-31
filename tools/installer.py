#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""One page that installs one build: python3 tools/installer.py PACKAGE.fwsc "Build 12" OUT.html [page]
The package is inside the page, so it works from a private repository, opened from the disk in Chrome or Edge."""
import base64, sys
from pathlib import Path
web = Path(__file__).resolve().parent.parent / "web"
pkg, build, out = sys.argv[1:4]
thing = "page" if "page" in sys.argv[4:] else "file"     # on the site, or a file on the disk
s = (web / "install.html").read_text()
for k, v in (("@@BUILD@@", build), ("@@THING@@", thing), ("@@OTA@@", (web / "fm1ota.js").read_text()), ("@@PKG@@", (web / "fm1pkg.js").read_text()), ("@@PACKAGE@@", base64.b64encode(Path(pkg).read_bytes()).decode())):
    assert s.count(k) == 1, k
    s = s.replace(k, v)
Path(out).write_text(s)
print(out, len(s))
