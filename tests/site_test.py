# SPDX-License-Identifier: GPL-3.0-only
# Nothing left unfilled on the site, and its own links lead somewhere.
import re, sys
from pathlib import Path
at = Path(sys.argv[1])
for f in ("index.html", "sim/index.html", "install/index.html"):
    s = (at / f).read_text()
    assert not re.search(r"@@[A-Z]+@@|<!--(NAV|HEAD|SRC)-->", s), f
    for h in re.findall(r'(?:href|src)="([^"#:]+)"', s):
        t = (at / f).parent / h
        assert (t / "index.html" if h.endswith("/") else t).exists(), (f, h)
print("site: all good")
