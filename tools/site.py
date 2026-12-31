#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The public site from one build: the simulator at the top, the installer under install/.
  ./build.sh; python3 tools/site.py PACKAGE.fwsc "Build 12" OUT"""
import subprocess, sys
from pathlib import Path
root = Path(__file__).resolve().parent.parent
pkg, build, out = sys.argv[1], sys.argv[2], Path(sys.argv[3])
SRC = "https://github.com/ransomania/pop-up-panic"
WHAT = "A silly groovebox for the M-VAVE FM-1 where every pop-up window is part of the tune. Play it in your browser."
ICON = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" shape-rendering="crispEdges"><path fill="#2c2350" d="M0 1h16v14H0z"/><path fill="#fffdf4" d="M1 6h14v8H1z"/><path fill="#c22f25" d="M1 2h14v3H1z"/><path fill="#ffcf33" d="M11 2h4v3h-4z"/><path fill="#2c2350" d="M4 8h2v2H4zM10 8h2v2h-2zM5 12h6v1H5z"/></svg>"""
(out / "install").mkdir(parents=True, exist_ok=True)
subprocess.run([sys.executable, str(root / "tools/installer.py"), pkg, build, str(out / "install/index.html"), "page"], check=True)
def head(up): return f'<meta name="description" content="{WHAT}">\n<link rel="icon" href="{up}icon.svg" type="image/svg+xml">'
def fill(s, **k):
    for n, v in k.items():
        assert s.count(f"<!--{n}-->") == 1, n
        s = s.replace(f"<!--{n}-->", v)
    return s
(out / "index.html").write_text(fill((root / "build/site/index.html").read_text(), HEAD=head(""), NAV=f'<nav aria-label="Pages"><a href="install/">Install on an FM-1</a><a href="{SRC}">Source</a></nav>'))
p = out / "install/index.html"
p.write_text(fill(p.read_text(), HEAD=head("../"), NAV='<p><a href="../">Play it in your browser</a></p>'))
(out / "icon.svg").write_text(ICON)
print(*sorted(str(f.relative_to(out)) for f in out.rglob("*") if f.is_file()))
